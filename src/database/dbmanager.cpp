#include "database/dbmanager.h"
#include <QCryptographicHash>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

namespace {
QString hashPassword(const QString& pw) {
    return QString::fromLatin1(
        QCryptographicHash::hash(pw.toUtf8(), QCryptographicHash::Sha256).toHex());
}
QString sortColumn(JournalSortField f) {
    switch (f) {
    case JournalSortField::Id:   return QStringLiteral("id");
    case JournalSortField::When: return QStringLiteral("when_ts");
    case JournalSortField::Who:  return QStringLiteral("who");
    case JournalSortField::What: return QStringLiteral("what");
    case JournalSortField::AlertId: return QStringLiteral("alert_id");
    case JournalSortField::Status: return QStringLiteral("status");
    case JournalSortField::Zone: return QStringLiteral("zone_id");
    case JournalSortField::Kind: return QStringLiteral("kind");
    }
    return QStringLiteral("id");
}
}

DbManager& DbManager::instance() {
    static DbManager m;
    return m;
}

bool DbManager::open(const QString& path) {
    if (open_) return true;
    connectionName_ = QStringLiteral("perimeter_db");
    auto db = QSqlDatabase::addDatabase("QSQLITE", connectionName_);
    db.setDatabaseName(path);
    if (!db.open()) return false;
    open_ = true;
    return true;
}

void DbManager::close() {
    if (!open_) return;
    {
        auto db = QSqlDatabase::database(connectionName_, false);
        if (db.isOpen()) db.close();
    }
    QSqlDatabase::removeDatabase(connectionName_);
    open_ = false;
}

bool DbManager::isOpen() const { return open_; }

bool DbManager::createSchema() {
    auto db = QSqlDatabase::database(connectionName_);
    QSqlQuery q(db);
    if (!q.exec("CREATE TABLE IF NOT EXISTS users ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "username TEXT UNIQUE NOT NULL,"
                "password_hash TEXT NOT NULL,"
                "role TEXT NOT NULL)")) return false;
    if (!q.exec("CREATE TABLE IF NOT EXISTS journal ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "alert_id INTEGER NOT NULL,"
                "when_ts TEXT NOT NULL,"
                "kind INTEGER NOT NULL,"
                "zone_id INTEGER NOT NULL,"
                "status INTEGER NOT NULL,"
                "who TEXT NOT NULL,"
                "what TEXT NOT NULL)")) return false;
    return true;
}

bool DbManager::seedUsers() {
    auto db = QSqlDatabase::database(connectionName_);
    QSqlQuery check(db);
    check.exec("SELECT COUNT(*) FROM users");
    if (check.next() && check.value(0).toInt() > 0) return true;

    db.transaction();
    QSqlQuery q(db);
    q.prepare("INSERT INTO users(username, password_hash, role) VALUES(?,?,?)");
    auto addUser = [&](const QString& u, const QString& p, Role r) {
        q.addBindValue(u);
        q.addBindValue(hashPassword(p));
        q.addBindValue(r == Role::Admin ? "Admin" : "User");
        return q.exec();
    };
    if (!addUser("admin",    "admin123", Role::Admin) ||
        !addUser("operator", "op123",    Role::User)) {
        db.rollback();
        return false;
    }
    return db.commit();
}

User DbManager::authenticate(const QString& username, const QString& password,
                             QString* errorOut) {
    auto db = QSqlDatabase::database(connectionName_);
    QSqlQuery q(db);
    q.prepare("SELECT id, username, role FROM users WHERE username = ? AND password_hash = ?");
    q.addBindValue(username);
    q.addBindValue(hashPassword(password));
    if (!q.exec() || !q.next()) {
        if (errorOut) *errorOut = QStringLiteral("Неверный логин или пароль");
        return {};
    }
    User u;
    u.id = q.value(0).toInt();
    u.username = q.value(1).toString();
    u.role = q.value(2).toString() == "Admin" ? Role::Admin : Role::User;
    return u;
}

bool DbManager::insertEntry(const JournalEntry& e, QString* errorOut) {
    return insertEntries({e}, errorOut);
}

bool DbManager::insertEntries(const std::vector<JournalEntry>& es, QString* errorOut) {
    if (es.empty()) return true;
    auto db = QSqlDatabase::database(connectionName_);
    db.transaction();
    QSqlQuery q(db);
    q.prepare("INSERT INTO journal(alert_id, when_ts, kind, zone_id, status, who, what) "
              "VALUES(?,?,?,?,?,?,?)");
    for (const auto& e : es) {
        q.addBindValue(e.alertId);
        q.addBindValue(e.when.toString(Qt::ISODate));
        q.addBindValue(static_cast<int>(e.kind));
        q.addBindValue(e.zoneId);
        q.addBindValue(static_cast<int>(e.status));
        q.addBindValue(e.who);
        q.addBindValue(e.what);
        if (!q.exec()) {
            if (errorOut) *errorOut = q.lastError().text();
            db.rollback();
            return false;
        }
    }
    return db.commit();
}

std::vector<JournalEntry> DbManager::queryEntries(JournalSortField sortField,
                                                  Qt::SortOrder order,
                                                  JournalSearchField searchField,
                                                  const QString& searchText,
                                                  QString* errorOut) {
    std::vector<JournalEntry> result;
    auto db = QSqlDatabase::database(connectionName_);
    QString sql = "SELECT id, alert_id, when_ts, kind, zone_id, status, who, what FROM journal";
    QStringList where;

    if (!searchText.isEmpty()) {
        QString esc = searchText;
        esc.replace("'", "''");
        switch (searchField) {
        case JournalSearchField::Any:
            where << QString("(who LIKE '%%1%' OR what LIKE '%%1%')").arg(esc);
            break;
        case JournalSearchField::Who:
            where << QString("who LIKE '%%1%'").arg(esc);
            break;
        case JournalSearchField::What:
            where << QString("what LIKE '%%1%'").arg(esc);
            break;
        }
    }
    if (!where.isEmpty()) sql += " WHERE " + where.join(" AND ");
    sql += " ORDER BY " + sortColumn(sortField)
         + (order == Qt::DescendingOrder ? " DESC" : " ASC");

    QSqlQuery q(db);
    if (!q.exec(sql)) {
        if (errorOut) *errorOut = q.lastError().text();
        return result;
    }
    while (q.next()) {
        JournalEntry e;
        e.id = q.value(0).toInt();
        e.alertId = q.value(1).toInt();
        e.when = QDateTime::fromString(q.value(2).toString(), Qt::ISODate);
        e.kind = static_cast<AlertKind>(q.value(3).toInt());
        e.zoneId = q.value(4).toInt();
        e.status = static_cast<AlertStatus>(q.value(5).toInt());
        e.who = q.value(6).toString();
        e.what = q.value(7).toString();
        result.push_back(e);
    }
    return result;
}

bool DbManager::deleteEntry(int id, Role callerRole, QString* errorOut) {
    if (callerRole != Role::Admin) {
        if (errorOut) *errorOut = QStringLiteral("Удаление доступно только администратору");
        return false;
    }
    auto db = QSqlDatabase::database(connectionName_);
    QSqlQuery q(db);
    q.prepare("DELETE FROM journal WHERE id = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }
    if (q.numRowsAffected() == 0) {
        if (errorOut) *errorOut = QStringLiteral("Запись не найдена");
        return false;
    }
    return true;
}