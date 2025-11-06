#pragma once
#include "parser.hpp"
#include <string>
#include <vector>

class StorageManager
{
public:
    StorageManager();
    bool createTable(const SQLCommand &cmd);
    bool insertRow(const SQLCommand &cmd);
    std::vector<std::vector<std::string>> readAllRows(const std::string &tableName);
};
