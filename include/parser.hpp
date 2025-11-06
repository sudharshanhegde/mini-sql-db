#pragma once
#include <string>
#include <vector>

struct SQLCommand
{
    std::string type;
    std::string tableName;
    std::vector<std::string> columns;
    std::vector<std::string> values;
    std::string condition;
};

class Parser
{
public:
    SQLCommand parse(const std::string &input);
};
