#include <QApplication>
#include <QMessageBox>
#include "database/dbmanager.h"
#include "ui/logindialog.h"
#include "ui/mainwindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    auto& db = DbManager::instance();
    if (!db.open("perimeter.db")) {
        QMessageBox::critical(nullptr, "Ошибка", "Не удалось открыть БД");
        return 1;
    }
    db.createSchema();
    db.seedUsers();

    LoginDialog dlg;
    if (dlg.exec() != QDialog::Accepted) return 0;

    MainWindow w(dlg.authenticatedUser());
    w.show();

    int rc = app.exec();
    db.close();
    return rc;
}