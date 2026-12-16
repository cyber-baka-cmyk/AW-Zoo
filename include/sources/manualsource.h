#pragma once
#include "alerts/ialertsource.h"

class ManualSource : public IAlertSource {
public:
    void push(AlertKind kind, int zoneId) { pending_.push_back({kind, zoneId}); }
    std::vector<NewAlert> poll() override {
        auto r = pending_;
        pending_.clear();
        return r;
    }
private:
    std::vector<NewAlert> pending_;
};