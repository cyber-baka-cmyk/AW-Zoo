#pragma once
#include "alerts/alertlog.h"
#include "journal/filejournalwriter.h"
#include "models/operator.h"
#include "models/shift.h"
#include <QObject>
#include <QString>
#include <atomic>
#include <vector>

class OperatorViewModel : public QObject {
    Q_OBJECT
public:
    explicit OperatorViewModel(QObject* parent = nullptr);

    const AlertLog& log() const { return log_; }
    const Shift& shift() const { return shift_; }
    const Operator& currentOperator() const { return operator_; }

    int selectedId() const { return selectedId_; }
    const Alert* selected() const;

    bool canAcknowledge() const;
    bool canDismiss() const;
    bool canEscalate() const;
    bool canAckByBoss() const;
    bool canDismissByBoss() const;
    bool isExporting() const { return exporting_; }
    bool isShiftClosed() const { return shift_.isClosed(); }

    QString operatorName() const { return operator_.name(); }
    int criticalThreshold() const { return operator_.criticalThreshold(); }
    int criticalZonesCount() const;

    const std::vector<::JournalEntry>& journal() const { return shift_.entries(); }

    bool applySettings(const QString& name, int threshold);

signals:
    void logChanged();
    void selectionChanged();
    void journalChanged();
    void statusChanged();
    void exportProgress(int percent);
    void exportFinished(bool cancelled);
    void shiftCloseFinished(bool ok);

public slots:
    void raiseAlert(AlertKind kind, int zoneId);
    void selectAlert(int id);
    void acknowledge();
    void dismiss();
    void escalate();
    void acknowledgeByBoss();
    void dismissByBoss();
    void closeShift(const QString& path);
    void startExport();
    void cancelExport();

private:
    AlertLog log_;
    Shift shift_;
    Operator operator_{QStringLiteral("Оператор-1"), 2};
    int selectedId_ = -1;
    bool exporting_ = false;
    std::atomic_bool cancelRequested_{false};
};