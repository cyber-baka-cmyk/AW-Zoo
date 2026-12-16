#pragma once
#include "journal/ijournalwriter.h"
#include "journal/journalentry.h"
#include "models/operator.h"
#include <QDateTime>
#include <stdexcept>
#include <vector>

class Shift {
public:
    Shift() : startedAt_(QDateTime::currentDateTime()) {}

    void addEntry(int alertId, const Operator& op, AlertKind kind, int zoneId,
                AlertStatus status, const QString& what) {
        if (!endedAt_.isNull())
            throw std::logic_error("Смена закрыта: новые записи запрещены");
        JournalEntry e;
        e.alertId = alertId;
        e.when    = QDateTime::currentDateTime();
        e.kind    = kind;
        e.zoneId  = zoneId;
        e.status  = status;
        e.who     = op.name();
        e.what    = what;
        entries_.push_back(e);
    }

    bool close(IJournalWriter& writer) {
        if (!endedAt_.isNull()) return false;
        if (!writer.write(entries_)) return false;
        endedAt_ = QDateTime::currentDateTime();
        return true;
    }

    const std::vector<JournalEntry>& entries() const { return entries_; }
    bool isClosed() const { return !endedAt_.isNull(); }

private:
    QDateTime startedAt_;
    QDateTime endedAt_;
    std::vector<JournalEntry> entries_;
};