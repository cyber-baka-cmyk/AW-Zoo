#pragma once
#include "models/user.h"
#include <QWidget>

class QComboBox;
class QLineEdit;
class QPushButton;
class QTableWidget;

class DbViewerWindow : public QWidget {
    Q_OBJECT
public:
    explicit DbViewerWindow(const User& user, QWidget* parent = nullptr);

private slots:
    void refresh();
    void onDelete();

private:
    User user_;
    QTableWidget* table_;
    QComboBox* sortFieldCombo_;
    QComboBox* sortOrderCombo_;
    QComboBox* searchFieldCombo_;
    QLineEdit* searchEdit_;
    QPushButton* deleteButton_;
};