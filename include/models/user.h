#pragma once
#include "models/role.h"
#include <QString>

struct User {
    int id = -1;
    QString username;
    Role role = Role::User;
    bool isValid() const { return id >= 0; }
};