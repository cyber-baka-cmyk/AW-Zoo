#include "journal/filejournalwriter.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

bool FileJournalWriter::write(const std::vector<JournalEntry>& entries) {
    QJsonArray arr;
    for (const auto& e : entries) {
        QJsonObject o;
        o["alertId"] = e.alertId;
        o["when"]    = e.when.toString(Qt::ISODate);
        o["kind"]    = static_cast<int>(e.kind);
        o["zoneId"]  = e.zoneId;
        o["status"]  = static_cast<int>(e.status);
        o["who"]     = e.who;
        o["what"]    = e.what;
        arr.append(o);
    }
    QFile f(path_);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    f.close();
    return true;
}