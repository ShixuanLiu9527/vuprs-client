#ifndef VUPRS_CLIENT_RECORDING_WRITER_H
#define VUPRS_CLIENT_RECORDING_WRITER_H

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <QJsonObject>
#include <QQueue>
#include <QString>
#include "core/beam_frame.h"

namespace vuprs
{
    namespace client
    {
        /**
         * @brief Writes BF frames to a self-describing .vbf file from a worker thread.
         */
        class RecordingWriter
        {
        public:
            using ErrorCallback = std::function<void(const QString &)>;
            /** Called from the writer thread once a run has fully finalized. */
            using FinishCallback = std::function<void(quint64 runId)>;

            RecordingWriter();
            ~RecordingWriter();

            RecordingWriter(const RecordingWriter &) = delete;
            RecordingWriter &operator=(const RecordingWriter &) = delete;

            void setErrorCallback(ErrorCallback callback);
            void setFinishCallback(FinishCallback callback);

            bool start(const QString &path, const QJsonObject &metadata,
                       int queueFrames = 512, int bitsPerSample = 16);
            void enqueue(const BeamFrame &frame);
            void stop();

            /** Ask the writer thread to drain and finalize without joining it. */
            void requestStop();
            /** Join a finished writer thread. Returns only after the thread ends. */
            void wait();
            bool isActive() const;
            bool isRunning() const;
            QString lastError() const;
            quint64 framesWritten() const;
            quint64 payloadBytes() const;
            quint64 droppedFrames() const;
            qint64 startedMs() const;
            /** Frames still queued when requestStop() last ran. */
            quint64 finalizeFrames() const;
            /** Identifier of the current (or most recent) run. */
            quint64 runId() const;

        private:
            void loop(const QString &partPath, const QString &finalPath,
                      QJsonObject metadata, quint64 runId, int bitsPerSample);
            void setError(const QString &error);

            mutable std::mutex mutex_;
            std::condition_variable condition_;
            std::thread thread_;
            QQueue<BeamFrame> queue_;
            int queueCapacity_ = 512;
            bool active_ = false;
            bool stopRequested_ = false;
            bool running_ = false;
            QString lastError_;
            quint64 framesWritten_ = 0;
            quint64 payloadBytes_ = 0;
            quint64 droppedFrames_ = 0;
            quint64 finalizeFrames_ = 0;
            quint64 nextRunId_ = 1;
            quint64 runId_ = 0;
            qint64 startedMs_ = 0;
            ErrorCallback errorCallback_;
            FinishCallback finishCallback_;
        };
    }
}

#endif
