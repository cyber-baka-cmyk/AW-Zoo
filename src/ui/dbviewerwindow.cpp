#include "ui/dbviewerwindow.h"
#include "database/dbmanager.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

DbViewerWindow::DbViewerWindow(const User& user, QWidget* parent)
    : QWidget(parent, Qt::Window), user_(user) {
    setWindowTitle(QStringLiteral("База данных — %1 (%2)")
                   .arg(user.username, roleToString(user.role)));
    resize(1000, 520);

    sortFieldCombo_ = new QComboBox(this);
    sortFieldCombo_->addItem("ID записи", static_cast<int>(JournalSortField::Id));
    sortFieldCombo_->addItem("#тревоги",  static_cast<int>(JournalSortField::AlertId));
    sortFieldCombo_->addItem("Время",     static_cast<int>(JournalSortField::When));
    sortFieldCombo_->addItem("Тип",       static_cast<int>(JournalSortField::Kind));
    sortFieldCombo_->addItem("Зона",      static_cast<int>(JournalSortField::Zone));
    sortFieldCombo_->addItem("Статус",    static_cast<int>(JournalSortField::Status));
    sortFieldCombo_->addItem("Кто",       static_cast<int>(JournalSortField::Who));
    sortFieldCombo_->addItem("Что",       static_cast<int>(JournalSortField::What));

    sortOrderCombo_ = new QComboBox(this);
    sortOrderCombo_->addItem("По возрастанию", static_cast<int>(Qt::AscendingOrder));
    sortOrderCombo_->addItem("По убыванию",    static_cast<int>(Qt::DescendingOrder));

    searchFieldCombo_ = new QComboBox(this);
    searchFieldCombo_->addItem("Везде",    static_cast<int>(JournalSearchField::Any));
    searchFieldCombo_->addItem("#тревоги", static_cast<int>(JournalSearchField::AlertId));
    searchFieldCombo_->addItem("Тип",      static_cast<int>(JournalSearchField::Kind));
    searchFieldCombo_->addItem("Зона",     static_cast<int>(JournalSearchField::Zone));
    searchFieldCombo_->addItem("Статус",   static_cast<int>(JournalSearchField::Status));
    searchFieldCombo_->addItem("Кто",      static_cast<int>(JournalSearchField::Who));
    searchFieldCombo_->addItem("Что",      static_cast<int>(JournalSearchField::What));

    searchEdit_ = new QLineEdit(this);
    searchEdit_->setPlaceholderText("Поиск...");

    deleteButton_ = new QPushButton("Удалить выбранную", this);
    if (user.role != Role::Admin) {
        deleteButton_->setEnabled(false);
        deleteButton_->setToolTip("Доступно только администратору");
    }

    auto* topRow = new QHBoxLayout;
    topRow->addWidget(new QLabel("Сортировать:"));
    topRow->addWidget(sortFieldCombo_);
    topRow->addWidget(sortOrderCombo_);
    topRow->addSpacing(12);
    topRow->addWidget(new QLabel("Поиск:"));
    topRow->addWidget(searchFieldCombo_);
    topRow->addWidget(searchEdit_, 1);

    table_ = new QTableWidget(this);
    table_->setColumnCount(8);
    table_->setHorizontalHeaderLabels(
        {"ID", "#тревоги", "Время", "Тип", "Зона", "Статус", "Кто", "Что"});
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->verticalHeader()->setVisible(false);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(topRow);
    layout->addWidget(table_);
    layout->addWidget(deleteButton_);

    connect(sortFieldCombo_,   QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DbViewerWindow::refresh);
    connect(sortOrderCombo_,   QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DbViewerWindow::refresh);
    connect(searchFieldCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DbViewerWindow::refresh);
    connect(searchEdit_,       &QLineEdit::textChanged,                             this, &DbViewerWindow::refresh);
    connect(deleteButton_,     &QPushButton::clicked,                               this, &DbViewerWindow::onDelete);

    refresh();
}

void DbViewerWindow::refresh() {
    auto sortField   = static_cast<JournalSortField>(sortFieldCombo_->currentData().toInt());
    auto sortOrder   = static_cast<Qt::SortOrder>(sortOrderCombo_->currentData().toInt());
    auto searchField = static_cast<JournalSearchField>(searchFieldCombo_->currentData().toInt());

    QString err;
    auto entries = DbManager::instance().queryEntries(
        sortField, sortOrder, searchField, searchEdit_->text().trimmed(), &err);
    if (!err.isEmpty()) {
        QMessageBox::warning(this, "Ошибка БД", err);
        return;
    }

    table_->setRowCount(0);
    table_->setRowCount(static_cast<int>(entries.size()));
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        const auto& e = entries[i];
        table_->setItem(i, 0, new QTableWidgetItem(QString::number(e.id)));
        table_->setItem(i, 1, new QTableWidgetItem(QString::number(e.alertId)));
        table_->setItem(i, 2, new QTableWidgetItem(e.when.toString("dd.MM.yyyy HH:mm:ss")));
        table_->setItem(i, 3, new QTableWidgetItem(kindToString(e.kind)));
        table_->setItem(i, 4, new QTableWidgetItem(QStringLiteral("Зона #%1").arg(e.zoneId)));
        table_->setItem(i, 5, new QTableWidgetItem(statusToString(e.status)));
        table_->setItem(i, 6, new QTableWidgetItem(e.who));
        table_->setItem(i, 7, new QTableWidgetItem(e.what));
    }
}

void DbViewerWindow::onDelete() {
    int row = table_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Нет выбора", "Выберите запись для удаления");
        return;
    }
    int id = table_->item(row, 0)->text().toInt();
    auto reply = QMessageBox::question(this, "Удалить?",
        QString("Удалить запись #%1?").arg(id));
    if (reply != QMessageBox::Yes) return;

    QString err;
    if (!DbManager::instance().deleteEntry(id, user_.role, &err)) {
        QMessageBox::warning(this, "Ошибка удаления", err);
        return;
    }
    refresh();
}