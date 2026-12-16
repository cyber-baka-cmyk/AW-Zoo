#pragma once
#include "alerts/alertkind.h"
#include <vector>

struct NewAlert {
    AlertKind kind;
    int zoneId;
};

class IAlertSource {
public:
    virtual ~IAlertSource() = default;
    virtual std::vector<NewAlert> poll() = 0;
};