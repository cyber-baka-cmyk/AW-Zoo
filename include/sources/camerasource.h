#pragma once
#include "alerts/ialertsource.h"

class CameraSource : public IAlertSource {
public:
    explicit CameraSource(int zoneId) : zoneId_(zoneId) {}

    std::vector<NewAlert> poll() override {
        ++counter_;
        if (counter_ % 5 == 0)
            return {{AlertKind::PersonBehindBarrier, zoneId_}};
        return {};
    }

private:
    int zoneId_;
    int counter_ = 0;
};