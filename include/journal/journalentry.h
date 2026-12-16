#pragma once
#include "alerts/alertkind.h"
#include "alerts/alertstatus.h"
#include <QDateTime>
#include <QString>

struct JournalEntry {
    int id = -1;
    int alertId = -1;
    AlertKind kind = AlertKind::Crowd;
    int zoneId = -1;
    AlertStatus status = AlertStatus::Active;
    QDateTime when;
    QString who;
    QString what;

    bool operator==(const JournalEntry& o) const {
        return when == o.when && who == o.who && what == o.what;
    }
};