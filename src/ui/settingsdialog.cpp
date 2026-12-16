#include "ui/settingsdialog.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(const QString& name, int threshold, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("Настройки"));
    setModal(true);

    nameEdit_ = new QLineEdit(name, this);
    thresholdSpin_ = new QSpinBox(this);
    thresholdSpin_->setRange(1, 999);
    thresholdSpin_->setValue(threshold);

    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Имя оператора:"), nameEdit_);
    form->addRow(QStringLiteral("Порог критичности зоны:"), thresholdSpin_);

    buttons_ = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons_);

    connect(buttons_, &QDialogButtonBox::accepted,
            this, &SettingsDialog::onAccepted);
    connect(buttons_, &QDialogButtonBox::rejected,
            this, &SettingsDialog::reject);
}

QString SettingsDialog::operatorName() const { return nameEdit_->text().trimmed(); }
int SettingsDialog::criticalThreshold() const { return thresholdSpin_->value(); }

void SettingsDialog::onAccepted() {
    if (operatorName().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("Имя оператора не может быть пустым."));
        return;
    }
    accept();
}