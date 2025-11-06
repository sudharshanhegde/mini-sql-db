#include "../include/transaction_manager.hpp"
#include <iostream>
#include <fstream>
#include <cstdio>
#include <algorithm>

// Windows-specific includes for directory operations (GCC 6.3.0 compatible)
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define mkdir(path, mode) _mkdir(path)
#else
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

// Helper function to trim whitespace
static std::string trim(const std::string &str)
{
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos)
        return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

// Helper function to copy a file
static bool copyFile(const std::string &source, const std::string &destination)
{
    std::ifstream src(source, std::ios::binary);
    if (!src.is_open())
    {
        std::cerr << "❌ Failed to open source file: " << source << std::endl;
        return false;
    }

    std::ofstream dst(destination, std::ios::binary);
    if (!dst.is_open())
    {
        std::cerr << "❌ Failed to create destination file: " << destination << std::endl;
        src.close();
        return false;
    }

    dst << src.rdbuf();
    src.close();
    dst.close();

    return true;
}

// Helper function to delete a file
static bool deleteFile(const std::string &filePath)
{
    return std::remove(filePath.c_str()) == 0;
}

// Helper function to check if directory exists
static bool directoryExists(const std::string &path)
{
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY));
#else
    struct stat info;
    return (stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode));
#endif
}

// Helper function to create directory
static bool createDirectory(const std::string &path)
{
    if (directoryExists(path))
        return true;
    return mkdir(path.c_str(), 0755) == 0;
}

TransactionManager::TransactionManager()
    : active(false), dataPath("data/"), tempPath("data/.transaction_temp/")
{
}

TransactionManager::TransactionManager(const std::string &dataDirectory)
    : active(false), dataPath(dataDirectory), tempPath(dataDirectory + ".transaction_temp/")
{
    // Ensure dataPath ends with '/'
    if (!dataPath.empty() && dataPath.back() != '/' && dataPath.back() != '\\')
    {
        dataPath += '/';
        tempPath = dataPath + ".transaction_temp/";
    }
}

std::vector<std::string> TransactionManager::getAllTableFiles()
{
    std::vector<std::string> files;

#ifdef _WIN32
    // Windows implementation
    WIN32_FIND_DATAA findData;
    std::string searchPath = dataPath + "*.tbl";
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                files.push_back(findData.cFileName);
            }
        } while (FindNextFileA(hFind, &findData) != 0);
        FindClose(hFind);
    }
#else
    // Unix/Linux implementation
    DIR *dir = opendir(dataPath.c_str());
    if (dir != nullptr)
    {
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr)
        {
            std::string filename = entry->d_name;
            if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".tbl")
            {
                files.push_back(filename);
            }
        }
        closedir(dir);
    }
#endif

    return files;
}

void TransactionManager::begin()
{
    if (active)
    {
        std::cerr << "⚠️  Transaction already active. Commit or rollback first." << std::endl;
        return;
    }

    // Create temporary directory
    if (!createDirectory(tempPath))
    {
        std::cerr << "❌ Failed to create temporary directory: " << tempPath << std::endl;
        return;
    }

    // Copy all .tbl files to temp directory
    copyFilesToTemp();

    active = true;
    std::cout << "🔄 Transaction started. All changes will be atomic." << std::endl;
}

void TransactionManager::copyFilesToTemp()
{
    backedUpTables.clear();
    std::vector<std::string> tableFiles = getAllTableFiles();

    for (const auto &filename : tableFiles)
    {
        std::string sourcePath = dataPath + filename;
        std::string destPath = tempPath + filename;

        if (copyFile(sourcePath, destPath))
        {
            backedUpTables.push_back(filename);
        }
        else
        {
            std::cerr << "⚠️  Warning: Failed to backup file: " << filename << std::endl;
        }
    }

    // Also backup index files (.idx)
#ifdef _WIN32
    WIN32_FIND_DATAA findData;
    std::string searchPath = dataPath + "*.idx";
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                std::string filename = findData.cFileName;
                std::string sourcePath = dataPath + filename;
                std::string destPath = tempPath + filename;
                copyFile(sourcePath, destPath);
            }
        } while (FindNextFileA(hFind, &findData) != 0);
        FindClose(hFind);
    }
#else
    DIR *dir = opendir(dataPath.c_str());
    if (dir != nullptr)
    {
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr)
        {
            std::string filename = entry->d_name;
            if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".idx")
            {
                std::string sourcePath = dataPath + filename;
                std::string destPath = tempPath + filename;
                copyFile(sourcePath, destPath);
            }
        }
        closedir(dir);
    }
#endif

    std::cout << "💾 Backed up " << backedUpTables.size() << " table(s) to temporary storage." << std::endl;
}

void TransactionManager::commit()
{
    if (!active)
    {
        std::cerr << "⚠️  No active transaction to commit." << std::endl;
        return;
    }

    // Simply delete the backup files - current state is the committed state
    deleteTempFiles();

    active = false;
    std::cout << "✅ Transaction committed successfully." << std::endl;
}

void TransactionManager::rollback()
{
    if (!active)
    {
        std::cerr << "⚠️  No active transaction to rollback." << std::endl;
        return;
    }

    // Restore files from temp directory
    restoreFilesFromTemp();

    // Clean up temp directory
    deleteTempFiles();

    active = false;
    std::cout << "↩️  Transaction rolled back. All changes reverted." << std::endl;
}

void TransactionManager::restoreFilesFromTemp()
{
    int restoredCount = 0;

    // First, delete all current .tbl files in data directory
    std::vector<std::string> currentFiles = getAllTableFiles();
    for (const auto &filename : currentFiles)
    {
        std::string filePath = dataPath + filename;
        deleteFile(filePath);
    }

    // Delete all .idx files
#ifdef _WIN32
    WIN32_FIND_DATAA findData;
    std::string searchPath = dataPath + "*.idx";
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                std::string filename = findData.cFileName;
                deleteFile(dataPath + filename);
            }
        } while (FindNextFileA(hFind, &findData) != 0);
        FindClose(hFind);
    }
#else
    DIR *dir = opendir(dataPath.c_str());
    if (dir != nullptr)
    {
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr)
        {
            std::string filename = entry->d_name;
            if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".idx")
            {
                deleteFile(dataPath + filename);
            }
        }
        closedir(dir);
    }
#endif

    // Restore backed up tables
    for (const auto &filename : backedUpTables)
    {
        std::string sourcePath = tempPath + filename;
        std::string destPath = dataPath + filename;

        if (copyFile(sourcePath, destPath))
        {
            restoredCount++;
        }
        else
        {
            std::cerr << "⚠️  Warning: Failed to restore file: " << filename << std::endl;
        }
    }

    // Restore backed up index files
#ifdef _WIN32
    searchPath = tempPath + "*.idx";
    hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                std::string filename = findData.cFileName;
                std::string sourcePath = tempPath + filename;
                std::string destPath = dataPath + filename;
                copyFile(sourcePath, destPath);
            }
        } while (FindNextFileA(hFind, &findData) != 0);
        FindClose(hFind);
    }
#else
    dir = opendir(tempPath.c_str());
    if (dir != nullptr)
    {
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr)
        {
            std::string filename = entry->d_name;
            if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".idx")
            {
                std::string sourcePath = tempPath + filename;
                std::string destPath = dataPath + filename;
                copyFile(sourcePath, destPath);
            }
        }
        closedir(dir);
    }
#endif

    std::cout << "🔙 Restored " << restoredCount << " table(s) from backup." << std::endl;
}

void TransactionManager::deleteTempFiles()
{
    // Delete all files in temp directory
#ifdef _WIN32
    WIN32_FIND_DATAA findData;
    std::string searchPath = tempPath + "*.*";
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                std::string filename = findData.cFileName;
                if (filename != "." && filename != "..")
                {
                    deleteFile(tempPath + filename);
                }
            }
        } while (FindNextFileA(hFind, &findData) != 0);
        FindClose(hFind);
    }

    // Remove directory
    _rmdir(tempPath.c_str());
#else
    DIR *dir = opendir(tempPath.c_str());
    if (dir != nullptr)
    {
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr)
        {
            std::string filename = entry->d_name;
            if (filename != "." && filename != "..")
            {
                deleteFile(tempPath + filename);
            }
        }
        closedir(dir);
    }

    // Remove directory
    rmdir(tempPath.c_str());
#endif

    backedUpTables.clear();
}
