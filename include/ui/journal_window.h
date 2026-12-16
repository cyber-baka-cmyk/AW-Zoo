#pragma once
#include <QWidget>

class QPlainTextEdit;
class OperatorViewModel;

// Немодальное второе окно. Только вид: данные берёт из ViewModel.
class ShiftJournalWindow : public QWidget {
    Q_OBJECT
public:
    explicit ShiftJournalWindow(OperatorViewModel* vm, QWidget* parent = nullptr);

private slots:
    void reload();

private:
    OperatorViewModel* vm_;
    QPlainTextEdit* view_;
};