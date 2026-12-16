#pragma once
#include <QString>

class Operator {
public:
    Operator(QString name, int threshold = 2)
        : name_(std::move(name)), criticalThreshold_(threshold) {}

    const QString& name() const { return name_; }
    int criticalThreshold() const { return criticalThreshold_; }

    bool applySettings(const QString& name, int threshold) {
        if (name.trimmed().isEmpty()) return false;
        if (threshold < 1) return false;
        name_ = name.trimmed();
        criticalThreshold_ = threshold;
        return true;
    }

private:
    QString name_;
    int criticalThreshold_;
};