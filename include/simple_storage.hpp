#pragma once
#include <string>
#include <vector>

class Storage
{
public:
    void createTable(const std::string &name, const std::vector<std::string> &columns);
    void insertRow(const std::string &table, const std::vector<std::string> &values);
    std::vector<std::string> selectAll(const std::string &table);
    std::vector<std::string> selectWhere(const std::string &table, const std::string &condition);
    int deleteWhere(const std::string &table, const std::string &condition);
    int updateWhere(const std::string &table, const std::string &column, const std::string &value, const std::string &condition);

    // Indexing methods
    void buildIndex(const std::string &table, const std::string &column);
    std::string findByIndex(const std::string &table, const std::string &column, const std::string &value);
};
