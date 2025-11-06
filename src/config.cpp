#include "../include/config.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

Config::Config()
{
    // Default configuration
    dataPath = "data/";
    logPath = "logs/";
    autoSave = true;
    enableLogging = true;

    // Try to load from file
    load();
}

std::string Config::trim(const std::string &str) const
{
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos)
        return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

void Config::load()
{
    std::ifstream file("config.txt");
    if (!file.is_open())
    {
        // No config file exists, use defaults
        std::cout << "⚠️  No config.txt found, using default settings." << std::endl;
        save(); // Create config file with defaults
        return;
    }

    std::string line;
    while (std::getline(file, line))
    {
        // Skip comments and empty lines
        line = trim(line);
        if (line.empty() || line[0] == '#')
            continue;

        // Parse key=value pairs
        size_t pos = line.find('=');
        if (pos == std::string::npos)
            continue;

        std::string key = trim(line.substr(0, pos));
        std::string value = trim(line.substr(pos + 1));

        // Set configuration values
        if (key == "dataPath")
        {
            dataPath = value;
        }
        else if (key == "logPath")
        {
            logPath = value;
        }
        else if (key == "autoSave")
        {
            autoSave = (value == "true" || value == "1");
        }
        else if (key == "enableLogging")
        {
            enableLogging = (value == "true" || value == "1");
        }
    }

    file.close();
    std::cout << "✅ Configuration loaded from config.txt" << std::endl;
}

void Config::save() const
{
    std::ofstream file("config.txt");
    if (!file.is_open())
    {
        std::cerr << "❌ Error: Could not create config.txt" << std::endl;
        return;
    }

    file << "# mini-sql-db Configuration File" << std::endl;
    file << "# Generated automatically - feel free to edit" << std::endl;
    file << std::endl;
    file << "# Path to database files (tables)" << std::endl;
    file << "dataPath=" << dataPath << std::endl;
    file << std::endl;
    file << "# Path to log files" << std::endl;
    file << "logPath=" << logPath << std::endl;
    file << std::endl;
    file << "# Auto-save after each operation (true/false)" << std::endl;
    file << "autoSave=" << (autoSave ? "true" : "false") << std::endl;
    file << std::endl;
    file << "# Enable command logging (true/false)" << std::endl;
    file << "enableLogging=" << (enableLogging ? "true" : "false") << std::endl;

    file.close();
    std::cout << "✅ Configuration saved to config.txt" << std::endl;
}

void Config::print() const
{
    std::cout << "========================================" << std::endl;
    std::cout << " Current Configuration" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Data Path:       " << dataPath << std::endl;
    std::cout << "Log Path:        " << logPath << std::endl;
    std::cout << "Auto Save:       " << (autoSave ? "enabled" : "disabled") << std::endl;
    std::cout << "Logging:         " << (enableLogging ? "enabled" : "disabled") << std::endl;
    std::cout << "========================================" << std::endl;
}
