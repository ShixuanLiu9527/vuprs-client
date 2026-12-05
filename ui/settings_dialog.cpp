#include "ui/settings_dialog.h"

#include <algorithm>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include "ui/app_icon.h"
#include "ui/panel_card.h"

namespace
{
    QFormLayout *MakeFormLayout()
    {
        auto *form = new QFormLayout;
        form->setContentsMargins(0, 0, 0, 0);
        form->setHorizontalSpacing(10);
        form->setVerticalSpacing(8);
        return form;
    }

    QLabel *MakeHint(const QString &text)
    {
        auto *label = new QLabel(text);
        label->setWordWrap(true);
        label->setProperty("role", "hint");
        return label;
    }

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
                                   const QString &suffix = QString())
    {
        auto *spin = new QDoubleSpinBox;
        spin->setRange(minimum, maximum);
        spin->setDecimals(1);
        spin->setValue(value);
        spin->setSingleStep(0.1);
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
                                              const ServerLimits &limits,
                                              QWidget *parent)
    : QDialog(parent), config_(config), algorithmValues_(algorithm), serverLimits_(limits)
{
    this->setWindowTitle(QStringLiteral("软件设置"));
    this->setWindowIcon(vuprs::client::makeSvgIcon(
        QStringLiteral(":/icons/action/gear.svg"), QColor(63, 111, 168), 24));
    this->setObjectName(QStringLiteral("settingsDialog"));
    this->setMinimumWidth(520);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);
    this->tabs_ = new QTabWidget;
    auto *tabs = this->tabs_;

    auto *client_page = new QWidget;
    client_page->setObjectName(QStringLiteral("settingsPage"));
    auto *client_layout = new QVBoxLayout(client_page);
    client_layout->setContentsMargins(10, 10, 10, 10);
    client_layout->setSpacing(8);

    auto *server_panel = new PanelCard(QStringLiteral("服务器"));
    auto *server_form = MakeFormLayout();
    server_panel->contentLayout()->addLayout(server_form);
    this->hostEdit_ = new QLineEdit(this->config_.host);
    this->portSpin_ = MakeSpin(1, 65535, this->config_.port);
    this->connectTimeoutSpin_ = MakeSpin(500, 30000, this->config_.connectTimeoutMs, QStringLiteral(" ms"));
    this->connectTimeoutSpin_->setSingleStep(500);
    this->commandTimeoutSpin_ = MakeSpin(500, 30000, this->config_.commandTimeoutMs, QStringLiteral(" ms"));
    this->commandTimeoutSpin_->setSingleStep(500);
    server_form->addRow(QStringLiteral("板卡地址"), this->hostEdit_);
    server_form->addRow(QStringLiteral("板卡端口"), this->portSpin_);
    server_form->addRow(QStringLiteral("连接超时"), this->connectTimeoutSpin_);
    server_form->addRow(QStringLiteral("命令超时"), this->commandTimeoutSpin_);
    SetFieldToolTip(server_form, this->hostEdit_,
                    QStringLiteral("连接板卡按钮使用的板卡 IP 或主机名. 保存到 client_config.json."));
    SetFieldToolTip(server_form, this->portSpin_,
                    QStringLiteral("连接板卡按钮使用的板卡 TCP 端口. 保存到 client_config.json."));
    SetFieldToolTip(server_form, this->connectTimeoutSpin_,
                    QStringLiteral("TCP 连接超时时间, 下次连接时生效."));
    SetFieldToolTip(server_form, this->commandTimeoutSpin_,
                    QStringLiteral("单条控制命令等待响应的超时时间, 下次启动后生效."));
    client_layout->addWidget(server_panel);

    auto *waveform_panel = new PanelCard(QStringLiteral("波形"));
    auto *waveform_form = MakeFormLayout();
    waveform_panel->contentLayout()->addLayout(waveform_form);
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
    auto *waveform_note = MakeHint(QStringLiteral("接收队列帧数在下次启动后生效."));
    waveform_form->addRow(waveform_note);
    client_layout->addWidget(waveform_panel);

    auto *recording_panel = new PanelCard(QStringLiteral("录制"));
    auto *recording_form = MakeFormLayout();
    recording_panel->contentLayout()->addLayout(recording_form);
    auto *directory_layout = new QHBoxLayout;
    this->recordingDirectoryEdit_ = new QLineEdit(this->config_.recordingDirectory);
    auto *browse_button = new QPushButton(QStringLiteral("选择目录..."));
    directory_layout->addWidget(this->recordingDirectoryEdit_, 1);
    directory_layout->addWidget(browse_button);
    this->recordingQueueSpin_ = MakeSpin(32, 8192, this->config_.recordingQueueFrames);
    this->recordingBitDepthCombo_ = new QComboBox;
    this->recordingBitDepthCombo_->addItem(QStringLiteral("16 bit (默认)"), 16);
    this->recordingBitDepthCombo_->addItem(QStringLiteral("32 bit"), 32);
    const int bit_depth_index =
        this->recordingBitDepthCombo_->findData(this->config_.recordingBitDepth);
    this->recordingBitDepthCombo_->setCurrentIndex(bit_depth_index >= 0 ? bit_depth_index : 0);
    this->recordingDirectoryEdit_->setToolTip(
        QStringLiteral("录制文件保存目录. 每次录制会在此新建 task<任务ID>_id<序号>.vbf."));
    recording_form->addRow(QStringLiteral("录制目录"), directory_layout);
    recording_form->addRow(QStringLiteral("录制位深"), this->recordingBitDepthCombo_);
    recording_form->addRow(QStringLiteral("录制队列帧数"), this->recordingQueueSpin_);
    SetFieldToolTip(recording_form, this->recordingBitDepthCombo_,
                    QStringLiteral("16 bit 对每帧做对称量化, 文件更小并记录 min/max/scale; "
                                   "32 bit 保存完整 Q16.16 原始值. 下一次录制开始时生效."));
    SetFieldToolTip(recording_form, this->recordingQueueSpin_,
                    QStringLiteral("录制线程队列容量, 下一次录制开始时生效."));
    auto *recording_note = MakeHint(
        QStringLiteral("录制位深和队列帧数在下一次录制开始时生效."));
    recording_form->addRow(recording_note);
    client_layout->addWidget(recording_panel);

    auto *general_note = MakeHint(
        QStringLiteral("命令超时在下次启动后生效. 其他设置在保存后立即应用."));
    client_layout->addWidget(general_note);
    client_layout->addStretch(1);
    tabs->addTab(client_page, QStringLiteral("客户端"));

    auto *algorithm_page = new QWidget;
    algorithm_page->setObjectName(QStringLiteral("settingsPage"));
    auto *algorithm_layout = new QVBoxLayout(algorithm_page);
    algorithm_layout->setContentsMargins(10, 10, 10, 10);
    algorithm_layout->setSpacing(8);

    auto *algorithm_panel = new PanelCard(QStringLiteral("算法参数"));
    auto *algorithm_form = MakeFormLayout();
    algorithm_panel->contentLayout()->addLayout(algorithm_form);
    const double fs_min = std::min(std::max(0.001, this->serverLimits_.minSamplingFrequencyHz),
                                   this->algorithmValues_.samplingFrequency);
    const double fs_max = std::max(std::max(fs_min, this->serverLimits_.maxSamplingFrequencyHz),
                                   this->algorithmValues_.samplingFrequency);
    const double frequency_max = std::max(this->serverLimits_.maxFrequencyHz,
                                          std::max(this->algorithmValues_.upperFrequency, fs_max / 2.0));
    const double velocity_max = std::max(this->serverLimits_.maxWaveVelocity,
                                         this->algorithmValues_.waveVelocity);
    this->samplingFrequencySpin_ = MakeDoubleSpin(
        fs_min, fs_max, this->algorithmValues_.samplingFrequency, QStringLiteral(" Hz"));
    this->waveVelocitySpin_ = MakeDoubleSpin(
        1.0, std::max(1.0, velocity_max), this->algorithmValues_.waveVelocity,
        QStringLiteral(" m/s"));
    this->lowerFrequencySpin_ = MakeDoubleSpin(
        0.1, std::max(0.1, frequency_max), this->algorithmValues_.lowerFrequency,
        QStringLiteral(" Hz"));
    this->upperFrequencySpin_ = MakeDoubleSpin(
        0.1, std::max(0.1, frequency_max), this->algorithmValues_.upperFrequency,
        QStringLiteral(" Hz"));
    this->snapshotWindowSpin_ = MakeDoubleSpin(
        1.0, 1000000.0, this->algorithmValues_.snapshotWindow);
    this->covarianceIndexSpin_ = MakeDoubleSpin(
        0.0, 0.9, this->algorithmValues_.covarianceAverage);
    algorithm_form->addRow(QStringLiteral("采样率 fs"), this->samplingFrequencySpin_);
    algorithm_form->addRow(QStringLiteral("声速"), this->waveVelocitySpin_);
    algorithm_form->addRow(QStringLiteral("通带下限"), this->lowerFrequencySpin_);
    algorithm_form->addRow(QStringLiteral("通带上限"), this->upperFrequencySpin_);
    algorithm_form->addRow(QStringLiteral("快照窗口"), this->snapshotWindowSpin_);
    algorithm_form->addRow(QStringLiteral("协方差平均"), this->covarianceIndexSpin_);
    SetFieldToolTip(algorithm_form, this->samplingFrequencySpin_,
                    QStringLiteral("波束形成器采样率, 单位 Hz. 范围由服务端能力决定; "
                                   "通带上限必须低于 fs/2."));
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
    auto *algorithm_buttons = new QHBoxLayout;
    auto *read_button = new QPushButton(QStringLiteral("读取"));
    auto *check_button = new QPushButton(QStringLiteral("检查"));
    read_button->setToolTip(QStringLiteral("读取服务端当前算法参数并刷新本页."));
    check_button->setToolTip(QStringLiteral("请求服务端检查当前参数, 不重启波束形成器."));
    algorithm_buttons->addWidget(read_button);
    algorithm_buttons->addWidget(check_button);
    algorithm_buttons->addStretch(1);
    algorithm_form->addRow(algorithm_buttons);
    this->algorithmStatusLabel_ = MakeHint(
        QStringLiteral("读取/检查 会立即请求服务器. 修改后点击底部 应用 保存并下发参数."));
    algorithm_form->addRow(this->algorithmStatusLabel_);
    algorithm_layout->addWidget(algorithm_panel);

    auto *scan_panel = new PanelCard(QStringLiteral("空间扫描"));
    auto *scan_form = MakeFormLayout();
    scan_panel->contentLayout()->addLayout(scan_form);
    this->scanAlgorithmCombo_ = new QComboBox;
    this->scanAlgorithmCombo_->addItem(QStringLiteral("CBF"), QStringLiteral("cbf"));
    this->scanAlgorithmCombo_->addItem(QStringLiteral("MVDR-DL"), QStringLiteral("mvdr_dl"));
    const int algorithm_index = this->scanAlgorithmCombo_->findData(this->config_.scanAlgorithm);
    this->scanAlgorithmCombo_->setCurrentIndex(algorithm_index >= 0 ? algorithm_index : 0);
    this->scanPointsSpin_ = MakeSpin(1, 10000, this->config_.scanPointsHalf);
    this->scanAltMinSpin_ = MakeDoubleSpin(
        10.1, 90.0, this->config_.scanAltMinDeg, QStringLiteral(" °"));
    scan_form->addRow(QStringLiteral("扫描算法"), this->scanAlgorithmCombo_);
    scan_form->addRow(QStringLiteral("扫描点数"), this->scanPointsSpin_);
    scan_form->addRow(QStringLiteral("最低俯仰角"), this->scanAltMinSpin_);
    SetFieldToolTip(scan_form, this->scanAlgorithmCombo_,
                    QStringLiteral("CBF 为常规波束形成(默认); MVDR-DL 使用对角加载协方差, "
                                   "求解失败时逐频点回退 CBF. 修改后重新开启扫描生效."));
    SetFieldToolTip(scan_form, this->scanPointsSpin_,
                    QStringLiteral("服务器斐波那契网格的 points(half) 参数, 默认 100. 普通使用无需修改."));
    SetFieldToolTip(scan_form, this->scanAltMinSpin_,
                    QStringLiteral("扫描半球最低俯仰角, 默认 15 度. 低于该角度的点不生成."));
    auto *scan_note = MakeHint(
        QStringLiteral("默认 CBF / 100 / 15 度. 扫描开启时修改并应用会自动重启扫描."));
    scan_form->addRow(scan_note);
    algorithm_layout->addWidget(scan_panel);
    algorithm_layout->addStretch(1);
    tabs->addTab(algorithm_page, QStringLiteral("算法与扫描"));

    auto *developer_page = new QWidget;
    developer_page->setObjectName(QStringLiteral("settingsPage"));
    auto *developer_layout = new QVBoxLayout(developer_page);
    developer_layout->setContentsMargins(10, 10, 10, 10);
    developer_layout->setSpacing(8);
    auto *developer_panel = new PanelCard(QStringLiteral("开发者"));
    auto *developer_form = MakeFormLayout();
    developer_panel->contentLayout()->addLayout(developer_form);
    auto *mock_button = new QPushButton(QStringLiteral("本地 Mock"));
    mock_button->setProperty("accent", true);
    mock_button->setIcon(vuprs::client::makeSvgIcon(
        QStringLiteral(":/icons/action/mock.svg"), QColor(255, 255, 255), 16));
    mock_button->setIconSize(QSize(16, 16));
    mock_button->setToolTip(QStringLiteral("连接本地 mock 127.0.0.1:18080, 用于无板卡联调."));
    developer_form->addRow(QStringLiteral("本地联调"), mock_button);
    developer_form->addRow(MakeHint(
        QStringLiteral("本地 Mock 连接 127.0.0.1:18080. 需要先启动 vuprs mock 服务.")));
    developer_layout->addWidget(developer_panel);
    developer_layout->addStretch(1);
    tabs->addTab(developer_page, QStringLiteral("开发者"));
    connect(mock_button, &QPushButton::clicked, this, &SettingsDialog::mockConnectRequested);

    layout->addWidget(tabs, 1);

    auto *buttons = new QDialogButtonBox;
    this->applyButton_ = buttons->addButton(QStringLiteral("应用"), QDialogButtonBox::AcceptRole);
    this->applyButton_->setProperty("accent", true);
    QPushButton *close_button = buttons->addButton(QStringLiteral("关闭"), QDialogButtonBox::RejectRole);
    close_button->setToolTip(QStringLiteral("关闭设置窗口; 未应用修改的字段会丢弃."));
    layout->addWidget(buttons);

    connect(read_button, &QPushButton::clicked, this, &SettingsDialog::readAlgorithmRequested);
    connect(check_button, &QPushButton::clicked, this, &SettingsDialog::checkAlgorithmRequested);
    connect(this->historySpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int history)
            {
                this->defaultWindowSpin_->setMaximum(std::max(1, std::min(120, history)));
            });
    this->defaultWindowSpin_->setMaximum(std::max(1, std::min(120, this->historySpin_->value())));
    this->defaultWindowSpin_->setValue(
        std::min(this->config_.defaultWindowSeconds, this->defaultWindowSpin_->maximum()));
    connect(browse_button, &QPushButton::clicked, this, &SettingsDialog::browseRecordingDirectory);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]()
            {
                if (!this->applying_)
                    emit this->applyRequested();
            });
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);

    for (QSpinBox *spin : this->findChildren<QSpinBox *>())
        connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingsDialog::markDirty);
    for (QDoubleSpinBox *spin : this->findChildren<QDoubleSpinBox *>())
        connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SettingsDialog::markDirty);
    for (QComboBox *combo : this->findChildren<QComboBox *>())
        connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingsDialog::markDirty);
    for (QLineEdit *edit : this->findChildren<QLineEdit *>())
        connect(edit, &QLineEdit::textEdited, this, &SettingsDialog::markDirty);
}

void vuprs::client::SettingsDialog::browseRecordingDirectory()
{
    const QString directory = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选择录制目录"), this->recordingDirectoryEdit_->text());
    if (!directory.isEmpty())
        this->recordingDirectoryEdit_->setText(directory);
}

vuprs::client::AlgorithmValues vuprs::client::SettingsDialog::currentAlgorithmValues() const
{
    AlgorithmValues values;
    values.samplingFrequency = this->samplingFrequencySpin_->value();
    values.waveVelocity = this->waveVelocitySpin_->value();
    values.lowerFrequency = this->lowerFrequencySpin_->value();
    values.upperFrequency = this->upperFrequencySpin_->value();
    values.snapshotWindow = this->snapshotWindowSpin_->value();
    values.covarianceAverage = this->covarianceIndexSpin_->value();
    return values;
}

void vuprs::client::SettingsDialog::setAlgorithmValues(const AlgorithmValues &values)
{
    const auto set_value = [](QDoubleSpinBox *spin, double value)
    {
        if (value < spin->minimum())
            spin->setMinimum(value);
        if (value > spin->maximum())
            spin->setMaximum(value);
        const QSignalBlocker blocker(spin);
        spin->setValue(value);
    };

    set_value(this->samplingFrequencySpin_, values.samplingFrequency);
    set_value(this->waveVelocitySpin_, values.waveVelocity);
    set_value(this->lowerFrequencySpin_, values.lowerFrequency);
    set_value(this->upperFrequencySpin_, values.upperFrequency);
    set_value(this->snapshotWindowSpin_, values.snapshotWindow);
    set_value(this->covarianceIndexSpin_, values.covarianceAverage);
    this->algorithmValues_ = values;
    this->markDirty();
}

void vuprs::client::SettingsDialog::setAlgorithmStatus(const QString &text)
{
    if (this->algorithmStatusLabel_ != nullptr)
        this->algorithmStatusLabel_->setText(text);
}

void vuprs::client::SettingsDialog::setCurrentTab(int index)
{
    if (this->tabs_ != nullptr)
        this->tabs_->setCurrentIndex(index);
}

void vuprs::client::SettingsDialog::accept()
{
    if (this->applyChanges())
        QDialog::accept();
}

bool vuprs::client::SettingsDialog::applyChanges()
{
    const QString host = this->hostEdit_->text().trimmed();
    const QString directory = QDir::cleanPath(this->recordingDirectoryEdit_->text().trimmed());
    if (!isValidHost(host))
    {
        QMessageBox::warning(this, QStringLiteral("软件设置"),
                             QStringLiteral("板卡地址格式无效"));
        return false;
    }
    if (directory.isEmpty() || directory == QStringLiteral("."))
    {
        QMessageBox::warning(this, QStringLiteral("软件设置"), QStringLiteral("录制目录不能为空"));
        return false;
    }

    const double fs = this->samplingFrequencySpin_->value();
    const double velocity = this->waveVelocitySpin_->value();
    const double lower = this->lowerFrequencySpin_->value();
    const double upper = this->upperFrequencySpin_->value();
    const double snapshot = this->snapshotWindowSpin_->value();
    const double covariance = this->covarianceIndexSpin_->value();
    if (fs <= 0.0 || velocity <= 0.0 || lower <= 0.0 || upper <= lower ||
        upper >= fs / 2.0 || snapshot < 1.0 || covariance < 0.0 || covariance >= 1.0)
    {
        QMessageBox::warning(
            this, QStringLiteral("软件设置"),
            QStringLiteral("算法参数无效: 需要 0 < 下限 < 上限 < fs/2, 声速 > 0, "
                           "快照 >= 1, 协方差在 [0,1)."));
        return false;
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
    this->config_.scanAlgorithm = this->scanAlgorithmCombo_->currentData().toString();
    this->config_.recordingDirectory = directory;
    this->config_.recordingQueueFrames = this->recordingQueueSpin_->value();
    this->config_.recordingBitDepth = this->recordingBitDepthCombo_->currentData().toInt();

    this->algorithmValues_ = this->currentAlgorithmValues();
    return true;
}

void vuprs::client::SettingsDialog::setServerReady(bool ready)
{
    this->serverReady_ = ready;
    if (this->tabs_ != nullptr)
        this->tabs_->setTabEnabled(1, ready);
    if (this->algorithmStatusLabel_ != nullptr && !ready)
    {
        this->algorithmStatusLabel_->setText(
            QStringLiteral("服务器身份未确认, 算法与扫描设置暂不可修改."));
    }
}

void vuprs::client::SettingsDialog::setApplyButtonText(const QString &text)
{
    if (this->applyButton_ != nullptr)
        this->applyButton_->setText(text);
}

void vuprs::client::SettingsDialog::setApplyPending()
{
    this->applying_ = true;
    this->dirtyWhileApplying_ = false;
    this->setApplyButtonText(QStringLiteral("应用中..."));
    if (this->applyButton_ != nullptr)
        this->applyButton_->setEnabled(false);
}

void vuprs::client::SettingsDialog::setApplySuccess()
{
    this->applying_ = false;
    if (this->dirtyWhileApplying_)
    {
        this->dirtyWhileApplying_ = false;
        this->setApplyButtonText(QStringLiteral("应用"));
    }
    else
    {
        this->setApplyButtonText(QStringLiteral("应用 ✓"));
    }
    if (this->applyButton_ != nullptr)
        this->applyButton_->setEnabled(true);
}

void vuprs::client::SettingsDialog::setApplyFailure(const QString &message)
{
    this->applying_ = false;
    this->dirtyWhileApplying_ = false;
    this->setApplyButtonText(QStringLiteral("应用失败"));
    if (this->applyButton_ != nullptr)
        this->applyButton_->setEnabled(true);
    if (!message.isEmpty())
        this->setAlgorithmStatus(message);
}

void vuprs::client::SettingsDialog::markDirty()
{
    if (this->applying_)
    {
        this->dirtyWhileApplying_ = true;
        return;
    }
    if (this->applyButton_ != nullptr && this->applyButton_->text() != QStringLiteral("应用"))
        this->applyButton_->setText(QStringLiteral("应用"));
}
