#include "ui/settings_dialog.h"

#include <algorithm>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

namespace
{
    QSpinBox *MakeSpin(int minimum, int maximum, int value, const QString &suffix = QString())
    {
        auto *spin = new QSpinBox;
        spin->setRange(minimum, maximum);
        spin->setValue(value);
        if (!suffix.isEmpty())
            spin->setSuffix(suffix);
        return spin;
    }

    QDoubleSpinBox *MakeDoubleSpin(double minimum, double maximum, double value,
                                   int decimals, const QString &suffix = QString())
    {
        auto *spin = new QDoubleSpinBox;
        spin->setRange(minimum, maximum);
        spin->setDecimals(decimals);
        spin->setValue(value);
        spin->setSingleStep(std::max(0.001, (maximum - minimum) / 1000.0));
        if (!suffix.isEmpty())
            spin->setSuffix(suffix);
        return spin;
    }

    void SetFieldToolTip(QFormLayout *form, QWidget *field, const QString &text)
    {
        field->setToolTip(text);
        if (QWidget *label = form->labelForField(field))
            label->setToolTip(text);
    }
}

vuprs::client::SettingsDialog::SettingsDialog(const AppConfig &config,
                                              const AlgorithmValues &algorithm,
                                              QWidget *parent)
    : QDialog(parent), config_(config), algorithmValues_(algorithm)
{
    this->setWindowTitle(QStringLiteral("软件设置"));
    this->setMinimumWidth(560);

    auto *layout = new QVBoxLayout(this);
    auto *tabs = new QTabWidget;

    auto *client_page = new QWidget;
    auto *client_layout = new QVBoxLayout(client_page);

    auto *server_group = new QGroupBox(QStringLiteral("服务器"));
    auto *server_form = new QFormLayout(server_group);
    this->hostEdit_ = new QLineEdit(this->config_.host);
    this->portSpin_ = MakeSpin(1, 65535, this->config_.port);
    this->connectTimeoutSpin_ = MakeSpin(500, 30000, this->config_.connectTimeoutMs, QStringLiteral(" ms"));
    this->connectTimeoutSpin_->setSingleStep(500);
    this->commandTimeoutSpin_ = MakeSpin(500, 30000, this->config_.commandTimeoutMs, QStringLiteral(" ms"));
    this->commandTimeoutSpin_->setSingleStep(500);
    server_form->addRow(QStringLiteral("直连板卡地址"), this->hostEdit_);
    server_form->addRow(QStringLiteral("直连板卡端口"), this->portSpin_);
    server_form->addRow(QStringLiteral("连接超时"), this->connectTimeoutSpin_);
    server_form->addRow(QStringLiteral("命令超时"), this->commandTimeoutSpin_);
    SetFieldToolTip(server_form, this->hostEdit_,
                    QStringLiteral("直连板卡按钮使用的板卡 IP 或主机名. 保存到 client_config.json."));
    SetFieldToolTip(server_form, this->portSpin_,
                    QStringLiteral("直连板卡按钮使用的板卡 TCP 端口. 保存到 client_config.json."));
    SetFieldToolTip(server_form, this->connectTimeoutSpin_,
                    QStringLiteral("TCP 连接超时时间, 下次连接时生效."));
    SetFieldToolTip(server_form, this->commandTimeoutSpin_,
                    QStringLiteral("单条控制命令等待响应的超时时间, 下次启动后生效."));
    client_layout->addWidget(server_group);

    auto *waveform_group = new QGroupBox(QStringLiteral("波形"));
    auto *waveform_form = new QFormLayout(waveform_group);
    this->historySpin_ = MakeSpin(5, 300, this->config_.historySeconds, QStringLiteral(" s"));
    this->defaultWindowSpin_ = MakeSpin(1, 120, this->config_.defaultWindowSeconds, QStringLiteral(" s"));
    this->beamQueueSpin_ = MakeSpin(32, 4096, this->config_.beamQueueFrames);
    waveform_form->addRow(QStringLiteral("历史长度"), this->historySpin_);
    waveform_form->addRow(QStringLiteral("默认窗口"), this->defaultWindowSpin_);
    waveform_form->addRow(QStringLiteral("接收队列帧数"), this->beamQueueSpin_);
    SetFieldToolTip(waveform_form, this->historySpin_,
                    QStringLiteral("实时波形环形缓存保留的历史时长, 单位秒. 修改后会重建缓存."));
    SetFieldToolTip(waveform_form, this->defaultWindowSpin_,
                    QStringLiteral("波形默认显示时间窗长度, 不能超过历史长度."));
    SetFieldToolTip(waveform_form, this->beamQueueSpin_,
                    QStringLiteral("网络接收与 UI 之间的 BF 帧队列容量, 下次启动后生效."));
    auto *waveform_note = new QLabel(QStringLiteral("接收队列帧数在下次启动后生效."));
    waveform_note->setWordWrap(true);
    waveform_form->addRow(waveform_note);
    client_layout->addWidget(waveform_group);

    auto *recording_group = new QGroupBox(QStringLiteral("录制"));
    auto *recording_form = new QFormLayout(recording_group);
    auto *directory_layout = new QHBoxLayout;
    this->recordingDirectoryEdit_ = new QLineEdit(this->config_.recordingDirectory);
    auto *browse_button = new QPushButton(QStringLiteral("选择目录..."));
    directory_layout->addWidget(this->recordingDirectoryEdit_, 1);
    directory_layout->addWidget(browse_button);
    this->recordingQueueSpin_ = MakeSpin(32, 8192, this->config_.recordingQueueFrames);
    this->recordingDirectoryEdit_->setToolTip(
        QStringLiteral("录制文件保存目录. 每次录制会在此新建 task<任务ID>_id<序号>.vbf."));
    recording_form->addRow(QStringLiteral("录制目录"), directory_layout);
    recording_form->addRow(QStringLiteral("录制队列帧数"), this->recordingQueueSpin_);
    SetFieldToolTip(recording_form, this->recordingQueueSpin_,
                    QStringLiteral("录制线程队列容量, 下一次录制开始时生效."));
    auto *recording_note = new QLabel(QStringLiteral("录制队列帧数在下一次录制开始时生效."));
    recording_note->setWordWrap(true);
    recording_form->addRow(recording_note);
    client_layout->addWidget(recording_group);

    auto *general_note = new QLabel(
        QStringLiteral("命令超时在下次启动后生效. 其他设置在保存后立即应用."));
    general_note->setWordWrap(true);
    client_layout->addWidget(general_note);
    client_layout->addStretch(1);
    tabs->addTab(client_page, QStringLiteral("客户端"));

    auto *algorithm_page = new QWidget;
    auto *algorithm_layout = new QVBoxLayout(algorithm_page);

    auto *algorithm_group = new QGroupBox(QStringLiteral("算法参数"));
    auto *algorithm_form = new QFormLayout(algorithm_group);
    this->waveVelocitySpin_ = MakeDoubleSpin(1.0, 100000.0,
                                             this->algorithmValues_.waveVelocity,
                                             3, QStringLiteral(" m/s"));
    this->lowerFrequencySpin_ = MakeDoubleSpin(0.1, 60000.0,
                                               this->algorithmValues_.lowerFrequency,
                                               3, QStringLiteral(" Hz"));
    this->upperFrequencySpin_ = MakeDoubleSpin(0.1, 60000.0,
                                               this->algorithmValues_.upperFrequency,
                                               3, QStringLiteral(" Hz"));
    this->snapshotWindowSpin_ = MakeDoubleSpin(1.0, 1000000.0,
                                               this->algorithmValues_.snapshotWindow,
                                               3);
    this->covarianceIndexSpin_ = MakeDoubleSpin(0.0, 0.999,
                                                this->algorithmValues_.covarianceAverage,
                                                3);
    algorithm_form->addRow(QStringLiteral("声速"), this->waveVelocitySpin_);
    algorithm_form->addRow(QStringLiteral("通带下限"), this->lowerFrequencySpin_);
    algorithm_form->addRow(QStringLiteral("通带上限"), this->upperFrequencySpin_);
    algorithm_form->addRow(QStringLiteral("快照窗口"), this->snapshotWindowSpin_);
    algorithm_form->addRow(QStringLiteral("协方差平均"), this->covarianceIndexSpin_);
    SetFieldToolTip(algorithm_form, this->waveVelocitySpin_,
                    QStringLiteral("介质声速, 单位 m/s. 用于波束形成和空间扫描."));
    SetFieldToolTip(algorithm_form, this->lowerFrequencySpin_,
                    QStringLiteral("带通滤波下限, 单位 Hz. 要求 0 < 下限 < 上限 < fs/2."));
    SetFieldToolTip(algorithm_form, this->upperFrequencySpin_,
                    QStringLiteral("带通滤波上限, 单位 Hz. 要求 0 < 下限 < 上限 < fs/2."));
    SetFieldToolTip(algorithm_form, this->snapshotWindowSpin_,
                    QStringLiteral("快照窗口大小, 用于协方差估计."));
    SetFieldToolTip(algorithm_form, this->covarianceIndexSpin_,
                    QStringLiteral("协方差矩阵平均系数, 范围 [0, 1)."));
    auto *algorithm_note = new QLabel(
        QStringLiteral("采样率 fs 在主界面设置. 修改后点击 OK 保存, 再回主界面点击 应用 下发."));
    algorithm_note->setWordWrap(true);
    algorithm_form->addRow(algorithm_note);
    algorithm_layout->addWidget(algorithm_group);

    auto *scan_group = new QGroupBox(QStringLiteral("空间扫描"));
    auto *scan_form = new QFormLayout(scan_group);
    this->scanPointsSpin_ = MakeSpin(1, 10000, this->config_.scanPointsHalf);
    this->scanAltMinSpin_ = MakeDoubleSpin(10.01, 90.0,
                                           this->config_.scanAltMinDeg,
                                           2, QStringLiteral(" °"));
    scan_form->addRow(QStringLiteral("扫描点数"), this->scanPointsSpin_);
    scan_form->addRow(QStringLiteral("最低俯仰角"), this->scanAltMinSpin_);
    SetFieldToolTip(scan_form, this->scanPointsSpin_,
                    QStringLiteral("服务器斐波那契网格的 points(half) 参数, 默认 100. 普通使用无需修改."));
    SetFieldToolTip(scan_form, this->scanAltMinSpin_,
                    QStringLiteral("扫描半球最低俯仰角, 默认 15 度. 低于该角度的点不生成."));
    auto *scan_note = new QLabel(
        QStringLiteral("默认 100 / 15 度. 重新开启扫描后生效."));
    scan_note->setWordWrap(true);
    scan_form->addRow(scan_note);
    algorithm_layout->addWidget(scan_group);
    algorithm_layout->addStretch(1);
    tabs->addTab(algorithm_page, QStringLiteral("算法与扫描"));

    layout->addWidget(tabs, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(buttons);

    connect(this->historySpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int history)
            {
                this->defaultWindowSpin_->setMaximum(std::max(1, std::min(120, history)));
            });
    this->defaultWindowSpin_->setMaximum(std::max(1, std::min(120, this->historySpin_->value())));
    this->defaultWindowSpin_->setValue(
        std::min(this->config_.defaultWindowSeconds, this->defaultWindowSpin_->maximum()));
    connect(browse_button, &QPushButton::clicked, this, &SettingsDialog::browseRecordingDirectory);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
}

void vuprs::client::SettingsDialog::browseRecordingDirectory()
{
    const QString directory = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选择录制目录"), this->recordingDirectoryEdit_->text());
    if (!directory.isEmpty())
        this->recordingDirectoryEdit_->setText(directory);
}

void vuprs::client::SettingsDialog::accept()
{
    const QString host = this->hostEdit_->text().trimmed();
    const QString directory = QDir::cleanPath(this->recordingDirectoryEdit_->text().trimmed());
    if (!isValidHost(host))
    {
        QMessageBox::warning(this, QStringLiteral("软件设置"),
                             QStringLiteral("直连板卡地址格式无效"));
        return;
    }
    if (directory.isEmpty() || directory == QStringLiteral("."))
    {
        QMessageBox::warning(this, QStringLiteral("软件设置"), QStringLiteral("录制目录不能为空"));
        return;
    }

    const double velocity = this->waveVelocitySpin_->value();
    const double lower = this->lowerFrequencySpin_->value();
    const double upper = this->upperFrequencySpin_->value();
    const double snapshot = this->snapshotWindowSpin_->value();
    const double covariance = this->covarianceIndexSpin_->value();
    if (velocity <= 0.0 || lower <= 0.0 || upper <= lower || snapshot < 1.0 ||
        covariance < 0.0 || covariance >= 1.0)
    {
        QMessageBox::warning(this, QStringLiteral("软件设置"),
                             QStringLiteral("算法参数无效: 需要 0 < 下限 < 上限, 声速 > 0, 快照 >= 1, 协方差在 [0,1)."));
        return;
    }

    this->config_.host = host;
    this->config_.port = static_cast<quint16>(this->portSpin_->value());
    this->config_.connectTimeoutMs = this->connectTimeoutSpin_->value();
    this->config_.commandTimeoutMs = this->commandTimeoutSpin_->value();
    this->config_.historySeconds = this->historySpin_->value();
    this->config_.defaultWindowSeconds = this->defaultWindowSpin_->value();
    this->config_.beamQueueFrames = this->beamQueueSpin_->value();
    this->config_.scanPointsHalf = this->scanPointsSpin_->value();
    this->config_.scanAltMinDeg = this->scanAltMinSpin_->value();
    this->config_.recordingDirectory = directory;
    this->config_.recordingQueueFrames = this->recordingQueueSpin_->value();

    this->algorithmValues_.waveVelocity = velocity;
    this->algorithmValues_.lowerFrequency = lower;
    this->algorithmValues_.upperFrequency = upper;
    this->algorithmValues_.snapshotWindow = snapshot;
    this->algorithmValues_.covarianceAverage = covariance;
    QDialog::accept();
}
