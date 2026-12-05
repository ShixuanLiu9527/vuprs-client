#include "ui/spectrum_widget.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <vector>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>

namespace
{
    const QColor kBackground(16, 24, 32);
    const QColor kPlotBackground(12, 20, 28);
    const QColor kGrid(42, 58, 74);
    const QColor kAxis(170, 190, 210);
    const QColor kText(225, 235, 245);
    const QColor kCurve(70, 210, 180);
    constexpr double kPi = 3.14159265358979323846;

    void Fft(std::vector<double> *real, std::vector<double> *imag)
    {
        const size_t n = real->size();
        for (size_t i = 1, j = 0; i < n; ++i)
        {
            size_t bit = n >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
            {
                std::swap((*real)[i], (*real)[j]);
                std::swap((*imag)[i], (*imag)[j]);
            }
        }
        for (size_t length = 2; length <= n; length <<= 1)
        {
            const double angle = -2.0 * kPi / static_cast<double>(length);
            const double w_len_real = std::cos(angle);
            const double w_len_imag = std::sin(angle);
            for (size_t i = 0; i < n; i += length)
            {
                double w_real = 1.0;
                double w_imag = 0.0;
                for (size_t j = 0; j < length / 2; ++j)
                {
                    const size_t even = i + j;
                    const size_t odd = i + j + length / 2;
                    const double odd_real = (*real)[odd] * w_real - (*imag)[odd] * w_imag;
                    const double odd_imag = (*real)[odd] * w_imag + (*imag)[odd] * w_real;
                    (*real)[odd] = (*real)[even] - odd_real;
                    (*imag)[odd] = (*imag)[even] - odd_imag;
                    (*real)[even] += odd_real;
                    (*imag)[even] += odd_imag;
                    const double next_real = w_real * w_len_real - w_imag * w_len_imag;
                    w_imag = w_real * w_len_imag + w_imag * w_len_real;
                    w_real = next_real;
                }
            }
        }
    }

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
        this->pending_ = true;
        ++this->pendingGeneration_;
    }
    this->condition_.notify_one();
}

void vuprs::client::SpectrumWidget::clear()
{
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        this->pending_ = false;
        this->pendingSamples_.clear();
        this->result_ = Result();
        this->hasData_ = false;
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
    int fft_size = 1;
    while (fft_size < source)
        fft_size <<= 1;
    fft_size = std::max(2, fft_size);
    result.fftSize = fft_size;

    std::vector<double> real(fft_size, 0.0);
    std::vector<double> imag(fft_size, 0.0);
    double window_sum = 0.0;
    for (int i = 0; i < source; ++i)
    {
        const double window = source > 1
                                  ? 0.5 * (1.0 - std::cos(2.0 * kPi * i / (source - 1)))
                                  : 1.0;
        real[i] = static_cast<double>(samples.at(offset + i)) * window;
        window_sum += window;
    }
    if (window_sum <= 0.0)
        window_sum = 1.0;

    Fft(&real, &imag);

    const int bins = fft_size / 2 + 1;
    result.frequencies.resize(bins);
    result.magnitudes.resize(bins);
    for (int k = 0; k < bins; ++k)
    {
        const double magnitude = std::sqrt(real[k] * real[k] + imag[k] * imag[k]) /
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
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        result = this->result_;
        has_data = this->hasData_;
    }

    const QRect plot(58, 48, std::max(80, this->width() - 88),
                     std::max(40, this->height() - 88));
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.fillRect(plot, kPlotBackground);

    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(kText);
    painter.drawText(QRect(16, 8, this->width() - 32, 20), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("频谱"));

    double max_value = 1.0;
    double min_value = 0.0;
    if (has_data)
    {
        max_value = *std::max_element(result.magnitudes.begin(), result.magnitudes.end());
        if (!std::isfinite(max_value) || max_value <= 0.0)
            max_value = 1.0;
        max_value *= 1.05;
    }
    painter.setPen(QPen(kGrid, 1));
    for (int i = 0; i <= 4; ++i)
    {
        const int y = plot.top() + plot.height() * i / 4;
        painter.drawLine(plot.left(), y, plot.right(), y);
        const double value = max_value - (max_value - min_value) * i / 4.0;
        painter.setPen(kAxis);
        painter.drawText(QRect(2, y - 9, plot.left() - 8, 18),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(value, 'g', 2));
        painter.setPen(QPen(kGrid, 1));
    }
    painter.setPen(kAxis);
    painter.drawText(QRect(2, plot.top() - 18, plot.left() - 8, 16),
                     Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("幅度"));

    const double nyquist = result.sampleRateHz > 0.0 ? result.sampleRateHz / 2.0 : 0.0;
    for (int i = 0; i <= 4; ++i)
    {
        const int x = plot.left() + plot.width() * i / 4;
        painter.setPen(QPen(kGrid, 1));
        painter.drawLine(x, plot.top(), x, plot.bottom());
        painter.setPen(kAxis);
        painter.drawText(QRect(x - 30, plot.bottom() + 4, 60, 16),
                         Qt::AlignHCenter | Qt::AlignTop,
                         has_data ? FormatFrequency(nyquist * i / 4.0)
                                  : QStringLiteral("-"));
    }
    if (!has_data || result.magnitudes.isEmpty())
    {
        painter.setPen(kAxis);
        painter.drawText(plot, Qt::AlignCenter, QStringLiteral("等待波形数据..."));
        return;
    }

    const double value_span = std::max(1e-12, max_value - min_value);
    QPainterPath curve;
    bool started = false;
    for (int i = 0; i < result.magnitudes.size(); ++i)
    {
        const double x = plot.left() +
                         plot.width() * result.frequencies[i] / std::max(1.0, nyquist);
        const double clamped = std::max(min_value, std::min(max_value, result.magnitudes[i]));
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
}
