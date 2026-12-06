#include "ui/widgets/spectrum_widget.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
#include <fftw3.h>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include "ui/i18n.h"
#include "ui/widgets/watermark.h"

namespace
{
    const QColor kBackground(16, 24, 32);
    const QColor kPlotBackground(12, 20, 28);
    const QColor kGrid(42, 58, 74);
    const QColor kAxis(170, 190, 210);
    const QColor kText(225, 235, 245);
    const QColor kCurve(70, 210, 180);
    constexpr double kPi = 3.14159265358979323846;

    QString FormatFrequency(double hz)
    {
        if (hz >= 1000.0)
            return QStringLiteral("%1k").arg(hz / 1000.0, 0, 'f', hz >= 10000.0 ? 0 : 1);
        return QStringLiteral("%1").arg(hz, 0, 'f', hz >= 100.0 ? 0 : 1);
    }
}

vuprs::client::SpectrumWidget::SpectrumWidget(QWidget *parent)
    : QWidget(parent)
{
    this->setMinimumWidth(320);
    this->setMinimumHeight(150);
    this->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    this->setMouseTracking(true);
    this->worker_ = std::thread([this]() { this->workerLoop(); });

    this->refreshTimer_ = new QTimer(this);
    this->refreshTimer_->setInterval(100);
    connect(this->refreshTimer_, &QTimer::timeout, this, [this]()
            {
                quint64 generation = 0;
                {
                    std::lock_guard<std::mutex> lock(this->mutex_);
                    generation = this->resultGeneration_;
                }
                if (generation != 0)
                    this->update();
            });
    this->refreshTimer_->start();
}

vuprs::client::SpectrumWidget::~SpectrumWidget()
{
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        this->stop_ = true;
    }
    this->condition_.notify_all();
    if (this->worker_.joinable())
        this->worker_.join();
    this->destroyPlan();
}

void vuprs::client::SpectrumWidget::setInput(const QVector<float> &samples, double sampleRateHz)
{
    if (samples.isEmpty() || !std::isfinite(sampleRateHz) || sampleRateHz <= 0.0)
        return;
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        if (this->stop_)
            return;
        this->pendingSamples_ = samples;
        this->pendingRate_ = sampleRateHz;
        this->statusMessage_.clear();
        this->pending_ = true;
        ++this->pendingGeneration_;
    }
    this->condition_.notify_one();
}

void vuprs::client::SpectrumWidget::setStatusMessage(const QString &message)
{
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        this->pending_ = false;
        this->pendingSamples_.clear();
        this->result_ = Result();
        this->hasData_ = false;
        this->statusMessage_ = message;
        this->cursorVisible_ = false;
        this->cursorDragging_ = false;
        ++this->resultGeneration_;
    }
    this->update();
}

void vuprs::client::SpectrumWidget::clear()
{
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        this->pending_ = false;
        this->pendingSamples_.clear();
        this->result_ = Result();
        this->hasData_ = false;
        this->statusMessage_.clear();
        this->cursorVisible_ = false;
        this->cursorDragging_ = false;
        ++this->resultGeneration_;
    }
    this->update();
}

void vuprs::client::SpectrumWidget::workerLoop()
{
    while (true)
    {
        QVector<float> samples;
        double sample_rate = 0.0;
        {
            std::unique_lock<std::mutex> lock(this->mutex_);
            this->condition_.wait(lock, [this]() { return this->stop_ || this->pending_; });
            if (this->stop_)
                return;
            samples = this->pendingSamples_;
            sample_rate = this->pendingRate_;
            this->pending_ = false;
        }
        if (samples.isEmpty() || sample_rate <= 0.0)
            continue;
        Result result = compute(samples, sample_rate);
        {
            std::lock_guard<std::mutex> lock(this->mutex_);
            if (!this->stop_)
            {
                this->result_ = std::move(result);
                this->hasData_ = !this->result_.magnitudes.isEmpty();
                ++this->resultGeneration_;
            }
        }
    }
}

void vuprs::client::SpectrumWidget::destroyPlan()
{
    if (this->plan_ != nullptr)
    {
        fftw_destroy_plan(static_cast<fftw_plan>(this->plan_));
        this->plan_ = nullptr;
    }
    if (this->planInput_ != nullptr)
    {
        fftw_free(this->planInput_);
        this->planInput_ = nullptr;
    }
    if (this->planOutput_ != nullptr)
    {
        fftw_free(this->planOutput_);
        this->planOutput_ = nullptr;
    }
    this->planSize_ = 0;
}

vuprs::client::SpectrumWidget::Result vuprs::client::SpectrumWidget::compute(
    const QVector<float> &samples, double sampleRateHz)
{
    Result result;
    result.sampleRateHz = sampleRateHz;
    result.sourceSamples = static_cast<int>(samples.size());
    if (samples.isEmpty() || sampleRateHz <= 0.0)
        return result;

    const int available = static_cast<int>(samples.size());
    int source = std::min(available, kMaxInputSamples);
    const int offset = available - source;
    const int fft_size = source;
    if (fft_size < 2)
        return result;
    result.fftSize = fft_size;

    if (this->planSize_ != fft_size || this->plan_ == nullptr)
    {
        this->destroyPlan();
        this->planInput_ = static_cast<double *>(
            fftw_malloc(sizeof(double) * static_cast<size_t>(fft_size)));
        this->planOutput_ = fftw_malloc(
            sizeof(fftw_complex) * static_cast<size_t>(fft_size / 2 + 1));
        if (this->planInput_ == nullptr || this->planOutput_ == nullptr)
        {
            this->destroyPlan();
            return result;
        }
        this->plan_ = fftw_plan_dft_r2c_1d(
            fft_size, this->planInput_,
            static_cast<fftw_complex *>(this->planOutput_), FFTW_ESTIMATE);
        if (this->plan_ == nullptr)
        {
            this->destroyPlan();
            return result;
        }
        this->planSize_ = fft_size;
    }

    double window_sum = 0.0;
    for (int i = 0; i < source; ++i)
    {
        const double window = source > 1
                                  ? 0.5 * (1.0 - std::cos(2.0 * kPi * i / (source - 1)))
                                  : 1.0;
        this->planInput_[i] = static_cast<double>(samples.at(offset + i)) * window;
        window_sum += window;
    }
    if (window_sum <= 0.0)
        window_sum = 1.0;
    fftw_execute(static_cast<fftw_plan>(this->plan_));

    const fftw_complex *spectrum = static_cast<const fftw_complex *>(this->planOutput_);
    const int bins = fft_size / 2 + 1;
    result.frequencies.resize(bins);
    result.magnitudes.resize(bins);
    for (int k = 0; k < bins; ++k)
    {
        const double magnitude =
            std::sqrt(spectrum[k][0] * spectrum[k][0] + spectrum[k][1] * spectrum[k][1]) /
            (window_sum * 0.5);
        const double gain = (k == 0 || k == fft_size / 2) ? 1.0 : 2.0;
        result.frequencies[k] = static_cast<double>(k) * sampleRateHz / fft_size;
        result.magnitudes[k] = magnitude * gain;
    }
    return result;
}

QSize vuprs::client::SpectrumWidget::sizeHint() const
{
    return QSize(640, 220);
}

QSize vuprs::client::SpectrumWidget::minimumSizeHint() const
{
    return QSize(320, 150);
}

QRect vuprs::client::SpectrumWidget::plotRect() const
{
    return QRect(72, 34, std::max(80, this->width() - 92),
                 std::max(40, this->height() - 64));
}

void vuprs::client::SpectrumWidget::mousePressEvent(QMouseEvent *event)
{
    const QRect plot = this->plotRect();
    if (event->button() == Qt::LeftButton &&
        plot.contains(event->position().toPoint()))
    {
        this->cursorDragging_ = true;
        this->cursorVisible_ = true;
        this->cursorX_ = std::max(plot.left(), std::min(plot.right(), event->position().toPoint().x()));
        this->update();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void vuprs::client::SpectrumWidget::mouseMoveEvent(QMouseEvent *event)
{
    const QRect plot = this->plotRect();
    const int x = event->position().toPoint().x();
    if (this->cursorDragging_)
    {
        this->cursorX_ = std::max(plot.left(), std::min(plot.right(), x));
        this->cursorVisible_ = true;
        this->update();
        event->accept();
        return;
    }
    if (plot.contains(event->position().toPoint()))
    {
        this->cursorX_ = x;
        this->cursorVisible_ = true;
        this->update();
    }
    else if (this->cursorVisible_)
    {
        this->cursorVisible_ = false;
        this->update();
    }
    QWidget::mouseMoveEvent(event);
}

void vuprs::client::SpectrumWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && this->cursorDragging_)
    {
        this->cursorDragging_ = false;
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void vuprs::client::SpectrumWidget::leaveEvent(QEvent *event)
{
    if (!this->cursorDragging_)
    {
        this->cursorVisible_ = false;
        this->update();
    }
    QWidget::leaveEvent(event);
}

void vuprs::client::SpectrumWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath background;
    background.addRoundedRect(QRectF(this->rect()).adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);
    painter.fillPath(background, kBackground);

    Result result;
    bool has_data = false;
    QString status_message;
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        result = this->result_;
        has_data = this->hasData_;
        status_message = this->statusMessage_;
    }

    painter.setPen(kText);
    painter.drawText(QRect(16, 8, this->width() - 32, 20), Qt::AlignLeft | Qt::AlignVCenter,
                     I18N("频谱"));

    if (!has_data || result.magnitudes.isEmpty())
    {
        const QRect empty_rect(0, 36, this->width(), this->height() - 36);
        drawAppWatermark(painter, empty_rect);
        const QRect text_rect = watermarkTextRect(empty_rect, QFontMetrics(painter.font()).height());
        painter.setPen(kAxis);
        painter.drawText(text_rect, Qt::AlignCenter,
                         status_message.isEmpty() ? I18N("等待波形数据...") : status_message);
        return;
    }

    const QRect plot = this->plotRect();
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.fillRect(plot, kPlotBackground);

    double max_value = *std::max_element(result.magnitudes.begin(), result.magnitudes.end());
    if (!std::isfinite(max_value) || max_value <= 0.0)
        max_value = 1.0;
    max_value *= 1.05;
    const double min_value = 0.0;
    const double value_span = std::max(1e-12, max_value - min_value);

    painter.setPen(QPen(kGrid, 1));
    for (int i = 0; i <= 4; ++i)
    {
        const int y = plot.top() + plot.height() * i / 4;
        painter.drawLine(plot.left(), y, plot.right(), y);
        const double value = max_value - (max_value - min_value) * i / 4.0;
        painter.setPen(kAxis);
        painter.drawText(QRect(2, y - 9, plot.left() - 8, 18),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(value, 'e', 1));
        painter.setPen(QPen(kGrid, 1));
    }
    painter.setPen(kAxis);

    const double nyquist = result.sampleRateHz / 2.0;
    for (int i = 0; i <= 4; ++i)
    {
        const int x = plot.left() + plot.width() * i / 4;
        painter.setPen(QPen(kGrid, 1));
        painter.drawLine(x, plot.top(), x, plot.bottom());
        painter.setPen(kAxis);
        painter.drawText(QRect(x - 30, plot.bottom() + 4, 60, 16),
                         Qt::AlignHCenter | Qt::AlignTop,
                         FormatFrequency(nyquist * i / 4.0));
    }

    const int bins = result.magnitudes.size();
    const int columns = std::max(1, plot.width());
    QPainterPath curve;
    bool started = false;
    for (int column = 0; column < columns; ++column)
    {
        const int bin_begin = static_cast<int>(
            static_cast<qint64>(column) * bins / columns);
        if (bin_begin >= bins)
            break;
        const int bin_end = std::max<int>(
            bin_begin + 1,
            static_cast<int>(static_cast<qint64>(column + 1) * bins / columns));
        double peak = 0.0;
        for (int bin = bin_begin; bin < std::min(bin_end, bins); ++bin)
            peak = std::max(peak, result.magnitudes[bin]);
        const double frequency = (bin_begin + std::min(bin_end, bins) - 1) * 0.5 *
                                 result.sampleRateHz / std::max(1, result.fftSize);
        const double x = plot.left() +
                         plot.width() * frequency / std::max(1.0, nyquist);
        const double clamped = std::max(min_value, std::min(max_value, peak));
        const double y = plot.bottom() - plot.height() * (clamped - min_value) / value_span;
        if (!started)
        {
            curve.moveTo(x, y);
            started = true;
        }
        else
        {
            curve.lineTo(x, y);
        }
    }
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(kCurve, 1.4));
    painter.drawPath(curve);

    if (this->cursorVisible_ && this->cursorX_ >= plot.left() && this->cursorX_ <= plot.right())
    {
        const double frequency = static_cast<double>(this->cursorX_ - plot.left()) /
                                 std::max(1, plot.width()) * nyquist;
        const int bin = std::max(0, std::min(
            bins - 1, static_cast<int>(std::lround(frequency / std::max(1.0, nyquist) * (bins - 1)))));
        const double magnitude = result.magnitudes[bin];
        const double clamped = std::max(min_value, std::min(max_value, magnitude));
        const double y = plot.bottom() - plot.height() * (clamped - min_value) / value_span;

        painter.setPen(QPen(QColor(255, 190, 80, 210), 1.0, Qt::DashLine));
        painter.drawLine(QPointF(this->cursorX_, plot.top()),
                         QPointF(this->cursorX_, plot.bottom()));
        painter.setPen(QPen(QColor(255, 210, 110), 1.5));
        painter.setBrush(QColor(255, 210, 110));
        painter.drawEllipse(QPointF(this->cursorX_, y), 3.5, 3.5);
        painter.setBrush(Qt::NoBrush);

        const QString text = QStringLiteral("f=%1 Hz  A=%2")
                                 .arg(FormatFrequency(result.frequencies[bin]))
                                 .arg(QString::number(magnitude, 'e', 2));
        const QFontMetrics metrics(this->font());
        const int text_width = metrics.horizontalAdvance(text) + 14;
        const int text_height = 20;
        int text_x = this->cursorX_ + 10;
        if (text_x + text_width > plot.right())
            text_x = this->cursorX_ - text_width - 10;
        const QRectF label(text_x, plot.top() + 8, text_width, text_height);
        QPainterPath label_background;
        label_background.addRoundedRect(label, 5, 5);
        painter.fillPath(label_background, QColor(10, 16, 22, 210));
        painter.setPen(QPen(QColor(255, 190, 80, 180), 1));
        painter.drawPath(label_background);
        painter.setPen(kText);
        painter.drawText(label, Qt::AlignCenter, text);
    }
}
