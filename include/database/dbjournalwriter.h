#pragma once
#include "journal/ijournalwriter.h"

class DbJournalWriter : public IJournalWriter {
public:
    bool write(const std::vector<JournalEntry>& entries) override;
};