#ifndef VUPRS_CLIENT_SETTINGS_DIALOG_H
#define VUPRS_CLIENT_SETTINGS_DIALOG_H

#include <QDialog>
#include "core/algorithm_values.h"
#include "core/app_config.h"

class QDoubleSpinBox;
class QLineEdit;
class QSpinBox;

namespace vuprs
{
    namespace client
    {
        class SettingsDialog : public QDialog
        {
            Q_OBJECT

        public:
            explicit SettingsDialog(const AppConfig &config,
                                    const AlgorithmValues &algorithm,
                                    QWidget *parent = nullptr);

            AppConfig config() const { return this->config_; }
            AlgorithmValues algorithmValues() const { return this->algorithmValues_; }

        public slots:
            void accept() override;

        private slots:
            void browseRecordingDirectory();

        private:
            AppConfig config_;
            AlgorithmValues algorithmValues_;
            QLineEdit *hostEdit_ = nullptr;
            QSpinBox *portSpin_ = nullptr;
            QSpinBox *connectTimeoutSpin_ = nullptr;
            QSpinBox *commandTimeoutSpin_ = nullptr;
            QSpinBox *historySpin_ = nullptr;
            QSpinBox *defaultWindowSpin_ = nullptr;
            QSpinBox *beamQueueSpin_ = nullptr;
            QSpinBox *scanPointsSpin_ = nullptr;
            QDoubleSpinBox *scanAltMinSpin_ = nullptr;
            QDoubleSpinBox *waveVelocitySpin_ = nullptr;
            QDoubleSpinBox *lowerFrequencySpin_ = nullptr;
            QDoubleSpinBox *upperFrequencySpin_ = nullptr;
            QDoubleSpinBox *snapshotWindowSpin_ = nullptr;
            QDoubleSpinBox *covarianceIndexSpin_ = nullptr;
            QLineEdit *recordingDirectoryEdit_ = nullptr;
            QSpinBox *recordingQueueSpin_ = nullptr;
        };
    }
}

#endif
