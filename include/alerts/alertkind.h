#pragma once
#include <QString>

enum class AlertKind {
    PersonBehindBarrier,
    OpenAviary,
    Crowd
};

inline QString kindToString(AlertKind k) {
    switch (k) {
    case AlertKind::PersonBehindBarrier: return QStringLiteral("человек за ограждением");
    case AlertKind::OpenAviary:          return QStringLiteral("открытый вольер");
    case AlertKind::Crowd:               return QStringLiteral("скопление");
    }
    return QStringLiteral("—");
}