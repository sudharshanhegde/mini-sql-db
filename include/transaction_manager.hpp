#pragma once
#include <string>
#include <vector>

class TransactionManager
{
private:
    bool active = false;
    std::string dataPath;
    std::string tempPath;
    std::vector<std::string> backedUpTables;

public:
    TransactionManager();
    explicit TransactionManager(const std::string &dataDirectory);

    void begin();
    void commit();
    void rollback();
    bool isActive() const { return active; }

private:
    void copyFilesToTemp();
    void restoreFilesFromTemp();
    void deleteTempFiles();
    std::vector<std::string> getAllTableFiles();
};
