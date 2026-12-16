#pragma once
#include "journal/ijournalwriter.h"
#include <QString>

class FileJournalWriter : public IJournalWriter {
public:
    explicit FileJournalWriter(QString path) : path_(std::move(path)) {}
    bool write(const std::vector<JournalEntry>& entries) override;
private:
    QString path_;
};