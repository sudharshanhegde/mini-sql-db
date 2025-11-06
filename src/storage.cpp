#include "../include/storage.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define mkdir(dir, mode) _mkdir(dir)
#else
#include <sys/types.h>
#endif

static bool fileExists(const std::string &path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0;
}

StorageManager::StorageManager()
{
    // Ensure data directory exists
    if (!fileExists("data"))
    {
        mkdir("data", 0755);
    }
}

bool StorageManager::createTable(const SQLCommand &cmd)
{
    std::string metaPath = "data/" + cmd.tableName + ".meta";
    std::string dataPath = "data/" + cmd.tableName + ".data";

    // Check if table already exists
    if (fileExists(metaPath))
    {
        std::cout << "Error: Table '" << cmd.tableName << "' already exists." << std::endl;
        return false;
    }

    // Write schema to .meta file (store column names)
    std::ofstream metaFile(metaPath);
    if (!metaFile)
    {
        std::cout << "Error: Could not create meta file." << std::endl;
        return false;
    }

    // Write columns as comma-separated values
    for (size_t i = 0; i < cmd.columns.size(); ++i)
    {
        metaFile << cmd.columns[i];
        if (i < cmd.columns.size() - 1)
            metaFile << ",";
    }
    metaFile << std::endl;
    metaFile.close();

    // Create empty .data file
    std::ofstream dataFile(dataPath);
    dataFile.close();

    std::cout << "Table '" << cmd.tableName << "' created successfully." << std::endl;
    return true;
}

bool StorageManager::insertRow(const SQLCommand &cmd)
{
    std::string metaPath = "data/" + cmd.tableName + ".meta";
    std::string dataPath = "data/" + cmd.tableName + ".data";

    // Check if table exists
    if (!fileExists(metaPath))
    {
        std::cout << "Error: Table '" << cmd.tableName << "' does not exist." << std::endl;
        return false;
    }

    // Append values to .data file
    std::ofstream dataFile(dataPath, std::ios::app);
    if (!dataFile)
    {
        std::cout << "Error: Could not open data file." << std::endl;
        return false;
    }

    // Write values as comma-separated
    for (size_t i = 0; i < cmd.values.size(); ++i)
    {
        dataFile << cmd.values[i];
        if (i < cmd.values.size() - 1)
            dataFile << ",";
    }
    dataFile << std::endl;
    dataFile.close();

    std::cout << "Row inserted into '" << cmd.tableName << "'." << std::endl;
    return true;
}

std::vector<std::vector<std::string>> StorageManager::readAllRows(const std::string &tableName)
{
    std::vector<std::vector<std::string>> rows;
    std::string dataPath = "data/" + tableName + ".data";

    // Check if table exists
    if (!fileExists(dataPath))
    {
        std::cout << "Error: Table '" << tableName << "' does not exist." << std::endl;
        return rows;
    }

    // Read all rows from .data file
    std::ifstream dataFile(dataPath);
    if (!dataFile)
    {
        std::cout << "Error: Could not open data file." << std::endl;
        return rows;
    }

    std::string line;
    while (std::getline(dataFile, line))
    {
        if (line.empty())
            continue;

        std::vector<std::string> row;
        std::stringstream ss(line);
        std::string value;

        while (std::getline(ss, value, ','))
        {
            row.push_back(value);
        }

        rows.push_back(row);
    }

    dataFile.close();
    return rows;
}
