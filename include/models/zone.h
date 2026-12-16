#pragma once
#include "models/animal.h"
#include <QString>
#include <utility>
#include <vector>

enum class ZoneKind { Aviary, Alley, FoodCourt, Entrance };
enum class Risk { Low, Medium, High };
enum class BarrierState { Closed, Open, Damaged };

class Barrier {
public:
    explicit Barrier(BarrierState s = BarrierState::Closed) : state_(s) {}
    BarrierState state() const { return state_; }
    bool isSecure() const { return state_ == BarrierState::Closed; }
    bool operator==(const Barrier& o) const { return state_ == o.state_; }
private:
    BarrierState state_;
};

class Zone {
public:
    Zone(int id, QString name, ZoneKind kind)
        : id_(id), name_(std::move(name)), kind_(kind) {}
    virtual ~Zone() = default;

    int id() const { return id_; }
    const QString& name() const { return name_; }
    ZoneKind kind() const { return kind_; }
    virtual Risk riskLevel() const { return Risk::Low; }

protected:
    int id_;
    QString name_;
    ZoneKind kind_;
};

class Aviary : public Zone {
public:
    Aviary(int id, QString name, Barrier barrier = Barrier{})
        : Zone(id, std::move(name), ZoneKind::Aviary), barrier_(barrier) {}

    void lock()   { barrier_ = Barrier(BarrierState::Closed); }
    void unlock() { barrier_ = Barrier(BarrierState::Open); }

    const Barrier& barrier() const { return barrier_; }
    void addAnimal(const Animal& a) { animals_.push_back(a); }
    const std::vector<Animal>& animals() const { return animals_; }

    Risk riskLevel() const override {
        return barrier_.isSecure() ? Risk::Medium : Risk::High;
    }

private:
    Barrier barrier_;
    std::vector<Animal> animals_;
};