#ifndef VUPRS_CLIENT_SPECTRUM_WIDGET_H
#define VUPRS_CLIENT_SPECTRUM_WIDGET_H

#include <condition_variable>
#include <mutex>
#include <thread>
#include <QVector>
#include <QWidget>

class QTimer;

namespace vuprs
{
    namespace client
    {
        /**
         * @brief Frequency spectrum of the currently displayed waveform window.
         *
         * The FFT runs on a worker thread. The caller snapshots the current
         * display window and hands it to setInput(); the widget paints the
         * latest result without blocking the UI thread.
         */
        class SpectrumWidget : public QWidget
        {
            Q_OBJECT

        public:
            /** Upper bound for samples used by one FFT update. */
            static constexpr int kMaxInputSamples = 262144;

            explicit SpectrumWidget(QWidget *parent = nullptr);
            ~SpectrumWidget() override;

            void setInput(const QVector<float> &samples, double sampleRateHz);
            void setStatusMessage(const QString &message);
            void clear();

            QSize sizeHint() const override;
            QSize minimumSizeHint() const override;

        protected:
            void paintEvent(QPaintEvent *event) override;
            void mousePressEvent(QMouseEvent *event) override;
            void mouseMoveEvent(QMouseEvent *event) override;
            void mouseReleaseEvent(QMouseEvent *event) override;
            void leaveEvent(QEvent *event) override;

        private:
            struct Result
            {
                QVector<double> frequencies;
                QVector<double> magnitudes;
                double sampleRateHz = 0.0;
                int sourceSamples = 0;
                int fftSize = 0;
            };

            void workerLoop();
            Result compute(const QVector<float> &samples, double sampleRateHz);
            void destroyPlan();
            QRect plotRect() const;

            std::thread worker_;
            std::mutex mutex_;
            std::condition_variable condition_;
            bool stop_ = false;
            bool pending_ = false;
            QVector<float> pendingSamples_;
            double pendingRate_ = 0.0;
            quint64 pendingGeneration_ = 0;
            quint64 resultGeneration_ = 0;
            Result result_;
            QTimer *refreshTimer_ = nullptr;
            bool hasData_ = false;
            QString statusMessage_;
            bool cursorVisible_ = false;
            bool cursorDragging_ = false;
            int cursorX_ = -1;
            void *plan_ = nullptr;
            double *planInput_ = nullptr;
            void *planOutput_ = nullptr;
            int planSize_ = 0;
        };
    }
}

#endif
