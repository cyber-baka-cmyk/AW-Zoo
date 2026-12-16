#pragma once
#include "journal/journalentry.h"
#include <vector>

class IJournalWriter {
public:
    virtual ~IJournalWriter() = default;
    virtual bool write(const std::vector<JournalEntry>& entries) = 0;
};