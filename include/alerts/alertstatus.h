#pragma once
#include <QString>

enum class AlertStatus {
    Active,
    Acknowledged,
    Dismissed,
    Escalated
};

inline QString statusToString(AlertStatus s) {
    switch (s) {
    case AlertStatus::Active:       return QStringLiteral("Активна");
    case AlertStatus::Acknowledged: return QStringLiteral("Подтверждена");
    case AlertStatus::Dismissed:    return QStringLiteral("Отклонена");
    case AlertStatus::Escalated:    return QStringLiteral("Эскалирована");
    }
    return QStringLiteral("—");
}