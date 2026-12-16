#pragma once
#include "alerts/alertkind.h"
#include "alerts/alertstatus.h"
#include <QDateTime>
#include <stdexcept>

class Alert {
public:
    Alert(int id, AlertKind kind, int zoneId, QDateTime raisedAt)
        : id_(id), kind_(kind), zoneId_(zoneId),
          raisedAt_(std::move(raisedAt)), status_(AlertStatus::Active) {}

    int id() const { return id_; }
    AlertKind kind() const { return kind_; }
    int zoneId() const { return zoneId_; }
    const QDateTime& raisedAt() const { return raisedAt_; }
    AlertStatus status() const { return status_; }

    void acknowledge() {
        if (status_ != AlertStatus::Active)
            throw std::logic_error("Подтвердить можно только активную тревогу");
        status_ = AlertStatus::Acknowledged;
    }
    void dismiss() {
        if (status_ != AlertStatus::Active)
            throw std::logic_error("Отклонить можно только активную тревогу");
        status_ = AlertStatus::Dismissed;
    }
    void escalate() {
        if (status_ != AlertStatus::Active)
            throw std::logic_error("Эскалировать можно только активную тревогу");
        status_ = AlertStatus::Escalated;
    }
    void acknowledgeByBoss() {
        if (status_ != AlertStatus::Escalated)
            throw std::logic_error("После эскалации подтверждает только старший");
        status_ = AlertStatus::Acknowledged;
    }
    void dismissByBoss() {
        if (status_ != AlertStatus::Escalated)
            throw std::logic_error("После эскалации отклоняет только старший");
        status_ = AlertStatus::Dismissed;
    }

private:
    int id_;
    AlertKind kind_;
    int zoneId_;
    QDateTime raisedAt_;
    AlertStatus status_;
};