#include "ui/journal_window.h"
#include "models/operator_view_model.h"
#include <QPlainTextEdit>
#include <QVBoxLayout>

ShiftJournalWindow::ShiftJournalWindow(OperatorViewModel* vm, QWidget* parent)
    : QWidget(parent, Qt::Window), vm_(vm) {
    setWindowTitle(QStringLiteral("Журнал смены"));
    resize(560, 360);
    view_ = new QPlainTextEdit(this);
    view_->setReadOnly(true);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(view_);
    connect(vm_, &OperatorViewModel::journalChanged, this, &ShiftJournalWindow::reload);
    reload();
}

void ShiftJournalWindow::reload() {
    QString text;
    for (const auto& e : vm_->journal()) {
        text += e.when.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"));
        text += QStringLiteral("  [") + e.who + QStringLiteral("]  ");
        text += e.what;
        text += QLatin1Char('\n');
    }
    if (vm_->isShiftClosed())
        text += QStringLiteral("\n— Смена закрыта —");
    view_->setPlainText(text);
}