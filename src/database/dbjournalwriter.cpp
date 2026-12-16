#include "database/dbjournalwriter.h"
#include "database/dbmanager.h"

bool DbJournalWriter::write(const std::vector<JournalEntry>& entries) {
    return DbManager::instance().insertEntries(entries);
}