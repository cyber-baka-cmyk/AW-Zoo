#include "ui/logindialog.h"
#include "database/dbmanager.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginDialog::LoginDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("Вход в систему"));
    setModal(true);

    usernameEdit_ = new QLineEdit(this);
    usernameEdit_->setPlaceholderText("admin / operator");
    passwordEdit_ = new QLineEdit(this);
    passwordEdit_->setEchoMode(QLineEdit::Password);

    errorLabel_ = new QLabel(this);
    errorLabel_->setStyleSheet("color: #c00;");

    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Логин:"),  usernameEdit_);
    form->addRow(QStringLiteral("Пароль:"), passwordEdit_);

    auto* loginBtn  = new QPushButton(QStringLiteral("Войти"),   this);
    auto* cancelBtn = new QPushButton(QStringLiteral("Отмена"),  this);
    loginBtn->setDefault(true);

    auto* btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(loginBtn);
    btnRow->addWidget(cancelBtn);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(errorLabel_);
    layout->addLayout(btnRow);

    connect(loginBtn,  &QPushButton::clicked, this, &LoginDialog::onLogin);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(passwordEdit_, &QLineEdit::returnPressed, this, &LoginDialog::onLogin);
}

void LoginDialog::onLogin() {
    QString err;
    User u = DbManager::instance().authenticate(
        usernameEdit_->text().trimmed(), passwordEdit_->text(), &err);
    if (!u.isValid()) { errorLabel_->setText(err); return; }
    user_ = u;
    accept();
}