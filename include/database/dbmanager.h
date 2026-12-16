#pragma once
#include "journal/journalentry.h"
#include "models/user.h"
#include <Qt>
#include <QString>
#include <vector>

enum class JournalSortField   { Id, AlertId, When, Kind, Zone, Status, Who, What };
enum class JournalSearchField { Any, AlertId, Kind, Zone, Status, Who, What };

class DbManager {
public:
    static DbManager& instance();

    bool open(const QString& path);
    void close();
    bool isOpen() const;
    bool createSchema();
    bool seedUsers();

    User authenticate(const QString& username, const QString& password,
                      QString* errorOut = nullptr);

    bool insertEntry(const JournalEntry& e, QString* errorOut = nullptr);
    bool insertEntries(const std::vector<JournalEntry>& es, QString* errorOut = nullptr);

    std::vector<JournalEntry> queryEntries(JournalSortField sortField,
                                           Qt::SortOrder order,
                                           JournalSearchField searchField,
                                           const QString& searchText,
                                           QString* errorOut = nullptr);

    bool deleteEntry(int id, Role callerRole, QString* errorOut = nullptr);

private:
    DbManager() = default;
    DbManager(const DbManager&) = delete;
    DbManager& operator=(const DbManager&) = delete;

    QString connectionName_;
    bool open_ = false;
};