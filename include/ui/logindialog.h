#pragma once
#include "models/user.h"
#include <QDialog>

class QLabel;
class QLineEdit;

class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(QWidget* parent = nullptr);
    User authenticatedUser() const { return user_; }

private slots:
    void onLogin();

private:
    QLineEdit* usernameEdit_;
    QLineEdit* passwordEdit_;
    QLabel* errorLabel_;
    User user_;
};