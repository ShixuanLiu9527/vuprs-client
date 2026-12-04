#include "record/scan_recording_writer.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include "record/scan_format.h"

vuprs::client::ScanRecordingWriter::ScanRecordingWriter() = default;

vuprs::client::ScanRecordingWriter::~ScanRecordingWriter()
{
    this->stop();
}

void vuprs::client::ScanRecordingWriter::setErrorCallback(ErrorCallback callback)
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->errorCallback_ = std::move(callback);
}

void vuprs::client::ScanRecordingWriter::setFinishCallback(FinishCallback callback)
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->finishCallback_ = std::move(callback);
}

bool vuprs::client::ScanRecordingWriter::start(const QString &path, const QJsonObject &metadata, int queueFrames)
{
    if (path.trimmed().isEmpty())
    {
        this->setError(QStringLiteral("扫描录制路径为空"));
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        if (this->running_)
        {
            this->lastError_ = QStringLiteral("上一段扫描录制仍在后台保存, 请稍后开始新录制");
            return false;
        }
    }
    if (this->thread_.joinable())
        this->thread_.join();

    QString finalPath = path;
    if (!finalPath.endsWith(QStringLiteral(".vscn"), Qt::CaseInsensitive))
        finalPath += QStringLiteral(".vscn");
    const QFileInfo info(finalPath);
    if (!QDir().mkpath(info.absolutePath()))
    {
        this->setError(QStringLiteral("无法创建扫描录制目录: ") + info.absolutePath());
        return false;
    }
    if (QFile::exists(finalPath))
    {
        this->setError(QStringLiteral("扫描录制文件已存在: ") + finalPath);
        return false;
    }
    const QString partPath = finalPath + QStringLiteral(".part");

    quint64 run_id = 0;
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        if (this->running_ || this->active_)
            return false;
        this->queue_.clear();
        this->queueCapacity_ = queueFrames <= 0 ? 1 : queueFrames;
        this->active_ = true;
        this->stopRequested_ = false;
        this->running_ = true;
        this->lastError_.clear();
        this->framesWritten_ = 0;
        this->payloadBytes_ = 0;
        this->droppedFrames_ = 0;
        this->finalizeFrames_ = 0;
        this->startedMs_ = QDateTime::currentMSecsSinceEpoch();
        this->runId_ = this->nextRunId_++;
        if (this->runId_ == 0)
            this->runId_ = this->nextRunId_++;
        run_id = this->runId_;
    }

    try
    {
        this->thread_ = std::thread([this, partPath, finalPath, metadata, run_id]()
                                    { this->loop(partPath, finalPath, metadata, run_id); });
    }
    catch (const std::exception &e)
    {
        {
            std::lock_guard<std::mutex> lock(this->mutex_);
            this->active_ = false;
            this->running_ = false;
        }
        this->setError(QStringLiteral("无法启动扫描录制线程: ") + QString::fromUtf8(e.what()));
        return false;
    }
    return true;
}

void vuprs::client::ScanRecordingWriter::enqueue(const ScanFrame &frame)
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    if (!this->active_)
        return;
    while (this->queue_.size() >= this->queueCapacity_)
    {
        this->queue_.dequeue();
        ++this->droppedFrames_;
    }
    this->queue_.enqueue(frame);
    this->condition_.notify_one();
}

void vuprs::client::ScanRecordingWriter::requestStop()
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    if (!this->running_ && !this->active_)
        return;
    this->finalizeFrames_ = this->framesWritten_ + static_cast<quint64>(this->queue_.size());
    this->active_ = false;
    this->stopRequested_ = true;
    this->condition_.notify_all();
}

void vuprs::client::ScanRecordingWriter::wait()
{
    if (this->thread_.joinable())
        this->thread_.join();
    std::lock_guard<std::mutex> lock(this->mutex_);
    this->active_ = false;
    this->running_ = false;
}

void vuprs::client::ScanRecordingWriter::stop()
{
    this->requestStop();
    this->wait();
}

bool vuprs::client::ScanRecordingWriter::isActive() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->active_;
}

bool vuprs::client::ScanRecordingWriter::isRunning() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->running_;
}

QString vuprs::client::ScanRecordingWriter::lastError() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->lastError_;
}

quint64 vuprs::client::ScanRecordingWriter::framesWritten() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->framesWritten_;
}

quint64 vuprs::client::ScanRecordingWriter::payloadBytes() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->payloadBytes_;
}

quint64 vuprs::client::ScanRecordingWriter::droppedFrames() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->droppedFrames_;
}

qint64 vuprs::client::ScanRecordingWriter::startedMs() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->startedMs_;
}

quint64 vuprs::client::ScanRecordingWriter::finalizeFrames() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->finalizeFrames_;
}

quint64 vuprs::client::ScanRecordingWriter::runId() const
{
    std::lock_guard<std::mutex> lock(this->mutex_);
    return this->runId_;
}

void vuprs::client::ScanRecordingWriter::setError(const QString &error)
{
    ErrorCallback callback;
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        if (this->lastError_.isEmpty())
            this->lastError_ = error;
        callback = this->errorCallback_;
    }
    if (callback)
        callback(error);
}

void vuprs::client::ScanRecordingWriter::loop(const QString &partPath,
                                              const QString &finalPath,
                                              QJsonObject metadata,
                                              quint64 runId)
{
    QFile file(partPath);
    bool ok = file.open(QIODevice::WriteOnly | QIODevice::Truncate);
    if (!ok)
        this->setError(QStringLiteral("无法打开扫描录制文件: ") + partPath);

    quint64 lastTimestampNs = 0;
    if (ok)
    {
        const QByteArray header = makeScanFileHeader(metadata);
        if (file.write(header) != header.size())
        {
            this->setError(QStringLiteral("写入扫描录制文件头失败"));
            ok = false;
        }
    }

    while (ok)
    {
        ScanFrame frame;
        bool has_frame = false;
        {
            std::unique_lock<std::mutex> lock(this->mutex_);
            this->condition_.wait(lock, [this]()
                                  { return !this->active_ || !this->queue_.isEmpty(); });
            if (!this->active_ && this->queue_.isEmpty())
                break;
            if (!this->queue_.isEmpty())
            {
                frame = this->queue_.dequeue();
                has_frame = true;
            }
        }
        if (!has_frame)
            continue;

        const QByteArray record = makeScanRecord(frame);
        if (file.write(record) != record.size())
        {
            this->setError(QStringLiteral("写入扫描记录失败"));
            ok = false;
            break;
        }
        lastTimestampNs = frame.timestampNs;
        {
            std::lock_guard<std::mutex> lock(this->mutex_);
            ++this->framesWritten_;
            this->payloadBytes_ += static_cast<quint64>(frame.values.size() * sizeof(qint32));
        }
    }

    if (ok)
    {
        quint64 frames = 0;
        quint64 bytes = 0;
        {
            std::lock_guard<std::mutex> lock(this->mutex_);
            frames = this->framesWritten_;
            bytes = this->payloadBytes_;
        }
        if (lastTimestampNs == 0)
            lastTimestampNs = static_cast<quint64>(QDateTime::currentMSecsSinceEpoch()) * 1000000ULL;
        const QByteArray footer = makeScanFooter(frames, bytes, lastTimestampNs);
        if (file.write(footer) != footer.size())
        {
            this->setError(QStringLiteral("写入扫描文件尾失败"));
            ok = false;
        }
    }

    if (file.isOpen())
    {
        file.flush();
        file.close();
    }
    if (ok)
    {
        QFile::remove(finalPath);
        if (!QFile::rename(partPath, finalPath))
            this->setError(QStringLiteral("无法完成扫描录制文件: ") + finalPath);
    }

    FinishCallback finish_callback;
    {
        std::lock_guard<std::mutex> lock(this->mutex_);
        this->active_ = false;
        this->running_ = false;
        finish_callback = this->finishCallback_;
    }
    this->condition_.notify_all();
    if (finish_callback)
        finish_callback(runId);
}
