#pragma once
#include <QDialog>

class QDialogButtonBox;
class QLineEdit;
class QSpinBox;

// Модальный диалог настроек. Cancel ничего не меняет - изменения
// применяются вызывающим только после Accepted.
class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    SettingsDialog(const QString& name, int threshold, QWidget* parent = nullptr);

    QString operatorName() const;
    int criticalThreshold() const;

private slots:
    void onAccepted();

private:
    QLineEdit* nameEdit_;
    QSpinBox* thresholdSpin_;
    QDialogButtonBox* buttons_;
};