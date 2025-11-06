#pragma once
#include <string>

class Config
{
public:
    std::string dataPath;
    std::string logPath;
    bool autoSave;
    bool enableLogging;

    Config();
    void load();
    void save() const;
    void print() const;

private:
    std::string trim(const std::string &str) const;
};
