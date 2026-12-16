#pragma once
#include "alerts/alert.h"
#include <memory>
#include <stdexcept>
#include <vector>

class AlertLog {
public:
    const std::vector<std::unique_ptr<Alert>>& alerts() const { return alerts_; }

    Alert& raise(AlertKind kind, int zoneId) {
        int id = alerts_.empty() ? 1 : alerts_.back()->id() + 1;
        alerts_.push_back(std::make_unique<Alert>(
            id, kind, zoneId, QDateTime::currentDateTime()));
        return *alerts_.back();
    }

    void acknowledge(int id) { find(id).acknowledge(); }
    void dismiss(int id)     { find(id).dismiss(); }
    void escalate(int id)    { find(id).escalate(); }
    void acknowledgeByBoss(int id) { find(id).acknowledgeByBoss(); }
    void dismissByBoss(int id)     { find(id).dismissByBoss(); }

    int activeCount() const {
        int n = 0;
        for (const auto& a : alerts_)
            if (a->status() == AlertStatus::Active) ++n;
        return n;
    }

private:
    Alert& find(int id) {
        for (auto& a : alerts_)
            if (a->id() == id) return *a;
        throw std::logic_error("Тревога не найдена");
    }

    std::vector<std::unique_ptr<Alert>> alerts_;
};