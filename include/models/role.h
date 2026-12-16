#pragma once
#include <QString>

enum class Role { User, Admin };

inline QString roleToString(Role r) {
    return r == Role::Admin ? QStringLiteral("Администратор")
                            : QStringLiteral("Пользователь");
}