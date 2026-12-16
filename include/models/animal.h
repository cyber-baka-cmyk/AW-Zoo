#pragma once
#include <QString>

class Animal {
public:
    Animal(int id, QString species, QString name)
        : id_(id), species_(std::move(species)), name_(std::move(name)) {}
    int id() const { return id_; }
    const QString& species() const { return species_; }
    const QString& name() const { return name_; }
private:
    int id_;
    QString species_;
    QString name_;
};