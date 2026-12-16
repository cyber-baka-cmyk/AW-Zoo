#include "models/operator_view_model.h"
#include <QFile>
#include <QFutureWatcher>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>
#include <QtConcurrent/QtConcurrentRun>

OperatorViewModel::OperatorViewModel(QObject* parent) : QObject(parent) {}

const Alert* OperatorViewModel::selected() const {
    if (selectedId_ < 0) return nullptr;
    for (const auto& a : log_.alerts())
        if (a->id() == selectedId_) return a.get();
    return nullptr;
}

bool OperatorViewModel::canAcknowledge() const {
    const Alert* a = selected();
    return a && a->status() == AlertStatus::Active && !exporting_;
}
bool OperatorViewModel::canDismiss() const {
    const Alert* a = selected();
    return a && a->status() == AlertStatus::Active && !exporting_;
}
bool OperatorViewModel::canEscalate() const {
    const Alert* a = selected();
    return a && a->status() == AlertStatus::Active && !exporting_;
}
bool OperatorViewModel::canAckByBoss() const {
    const Alert* a = selected();
    return a && a->status() == AlertStatus::Escalated && !exporting_;
}
bool OperatorViewModel::canDismissByBoss() const {
    const Alert* a = selected();
    return a && a->status() == AlertStatus::Escalated && !exporting_;
}

int OperatorViewModel::criticalZonesCount() const {
    QHash<int, int> perZone;
    for (const auto& a : log_.alerts())
        if (a->status() == AlertStatus::Active)
            perZone[a->zoneId()]++;
    int n = 0;
    for (auto v : perZone)
        if (v >= operator_.criticalThreshold()) ++n;
    return n;
}

void OperatorViewModel::raiseAlert(AlertKind kind, int zoneId) {
    log_.raise(kind, zoneId);
    emit logChanged();
    emit statusChanged();
}

void OperatorViewModel::selectAlert(int id) {
    if (selectedId_ == id) return;
    selectedId_ = id;
    emit selectionChanged();
}

void OperatorViewModel::acknowledge() {
    const Alert* a = selected();
    if (!a || a->status() != AlertStatus::Active) return;
    try { log_.acknowledge(a->id()); } catch (const std::exception&) { return; }
    shift_.addEntry(a->id(), operator_, a->kind(), a->zoneId(),
                AlertStatus::Acknowledged, QStringLiteral("Подтверждена"));
    emit logChanged(); emit selectionChanged(); emit statusChanged(); emit journalChanged();
}

void OperatorViewModel::dismiss() {
    const Alert* a = selected();
    if (!a || a->status() != AlertStatus::Active) return;
    try { log_.dismiss(a->id()); } catch (const std::exception&) { return; }
    shift_.addEntry(a->id(), operator_, a->kind(), a->zoneId(),
                AlertStatus::Dismissed, QStringLiteral("Отклонена"));
    emit logChanged(); emit selectionChanged(); emit statusChanged(); emit journalChanged();
}

void OperatorViewModel::escalate() {
    const Alert* a = selected();
    if (!a || a->status() != AlertStatus::Active) return;
    try { log_.escalate(a->id()); } catch (const std::exception&) { return; }
    shift_.addEntry(a->id(), operator_, a->kind(), a->zoneId(),
                AlertStatus::Escalated, QStringLiteral("Эскалирована старшему"));
    emit logChanged(); emit selectionChanged(); emit statusChanged(); emit journalChanged();
}

void OperatorViewModel::acknowledgeByBoss() {
    const Alert* a = selected();
    if (!a || a->status() != AlertStatus::Escalated) return;
    try { log_.acknowledgeByBoss(a->id()); } catch (const std::exception&) { return; }
    shift_.addEntry(a->id(), operator_, a->kind(), a->zoneId(),
                AlertStatus::Acknowledged, QStringLiteral("Подтверждена старшим"));
    emit logChanged(); emit selectionChanged(); emit statusChanged(); emit journalChanged();
}

void OperatorViewModel::dismissByBoss() {
    const Alert* a = selected();
    if (!a || a->status() != AlertStatus::Escalated) return;
    try { log_.dismissByBoss(a->id()); } catch (const std::exception&) { return; }
    shift_.addEntry(a->id(), operator_, a->kind(), a->zoneId(),
                AlertStatus::Dismissed, QStringLiteral("Отклонена старшим"));
    emit logChanged(); emit selectionChanged(); emit statusChanged(); emit journalChanged();
}

void OperatorViewModel::closeShift(const QString& path) {
    FileJournalWriter writer(path);
    const bool ok = shift_.close(writer);
    emit shiftCloseFinished(ok);
    emit statusChanged();
}

bool OperatorViewModel::applySettings(const QString& name, int threshold) {
    const bool ok = operator_.applySettings(name, threshold);
    if (ok) emit statusChanged();
    return ok;
}

void OperatorViewModel::startExport() {
    if (exporting_) return;
    exporting_ = true;
    cancelRequested_ = false;
    emit statusChanged();
    emit exportProgress(0);

    QJsonArray arr;
    for (const auto& e : shift_.entries()) {
        QJsonObject o;
        o["when"] = e.when.toString(Qt::ISODate);
        o["who"]  = e.who;
        o["what"] = e.what;
        arr.append(o);
    }
    const QString path = QStringLiteral("shift_journal.json");

    auto* watcher = new QFutureWatcher<void>(this);
    connect(watcher, &QFutureWatcher<void>::finished, this, [this, watcher] {
        const bool cancelled = cancelRequested_.load();
        watcher->deleteLater();
        exporting_ = false;
        emit statusChanged();
        emit exportFinished(cancelled);
    });

    watcher->setFuture(QtConcurrent::run([this, arr, path] {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
        const QByteArray data = QJsonDocument(arr).toJson(QJsonDocument::Indented);
        const int chunk = qMax(1, data.size() / 20);
        for (int pos = 0; pos < data.size(); pos += chunk) {
            if (cancelRequested_.load()) { file.close(); file.remove(path); return; }
            file.write(data.mid(pos, chunk));
            file.flush();
            QThread::msleep(250);
            emit exportProgress(qMin(100, (pos + chunk) * 100 / data.size()));
        }
        file.close();
    }));
}

void OperatorViewModel::cancelExport() {
    if (exporting_) cancelRequested_ = true;
}