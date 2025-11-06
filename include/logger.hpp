#pragma once
#include <string>

class Logger
{
public:
    Logger();
    void logCommand(const std::string &cmd);
    void logResult(const std::string &result);
    void logError(const std::string &error);

private:
    void ensureLogDirectory();
    std::string getCurrentTimestamp();
};
