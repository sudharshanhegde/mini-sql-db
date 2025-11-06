#include "../include/logger.hpp"
#include <fstream>
#include <iostream>
#include <ctime>
#include <iomanip>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(dir) _mkdir(dir)
#else
#include <sys/stat.h>
#define MKDIR(dir) mkdir(dir, 0755)
#endif

Logger::Logger()
{
    ensureLogDirectory();
}

void Logger::ensureLogDirectory()
{
    static bool checked = false;
    if (!checked)
    {
        MKDIR("logs");
        checked = true;
    }
}

std::string Logger::getCurrentTimestamp()
{
    std::time_t now = std::time(nullptr);
    std::tm *localTime = std::localtime(&now);

    char buffer[20];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime);
    return std::string(buffer);
}

void Logger::logCommand(const std::string &cmd)
{
    ensureLogDirectory();
    std::ofstream logFile("logs/commands.log", std::ios::app);
    if (logFile.is_open())
    {
        logFile << "[" << getCurrentTimestamp() << "] COMMAND: " << cmd << std::endl;
        logFile.close();
    }
    else
    {
        std::cerr << "⚠️  Warning: Could not write to log file." << std::endl;
    }
}

void Logger::logResult(const std::string &result)
{
    ensureLogDirectory();
    std::ofstream logFile("logs/commands.log", std::ios::app);
    if (logFile.is_open())
    {
        logFile << "[" << getCurrentTimestamp() << "] RESULT: " << result << std::endl;
        logFile.close();
    }
}

void Logger::logError(const std::string &error)
{
    ensureLogDirectory();
    std::ofstream logFile("logs/commands.log", std::ios::app);
    if (logFile.is_open())
    {
        logFile << "[" << getCurrentTimestamp() << "] ERROR: " << error << std::endl;
        logFile.close();
    }
}
