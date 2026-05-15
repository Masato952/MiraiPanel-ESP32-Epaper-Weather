#include "FileSystemManager.h"

bool FileSystemManager::begin(bool formatOnFail)
{
    static bool g_fsMounted = false;
    if (g_fsMounted)
    {
        return true;
    }

    g_fsMounted =
        FILESYSTEM.begin(formatOnFail);

    if (!g_fsMounted)
    {
        Serial.println(
            "[FileSystem] Mount FAILED"
        );

        while (1)
        {
            delay(1000);
        }
    }

    printInfo();

    return true;
}

// =========================
// const char* versions
// =========================

File FileSystemManager::open(
    const char* path,
    const char* mode
)
{
    return FILESYSTEM.open(path, mode);
}

bool FileSystemManager::exists(
    const char* path
)
{
    return FILESYSTEM.exists(path);
}

bool FileSystemManager::remove(
    const char* path
)
{
    return FILESYSTEM.remove(path);
}

// =========================
// String versions
// =========================

File FileSystemManager::open(
    const String& path,
    const char* mode
)
{
    return FILESYSTEM.open(path.c_str(), mode);
}

bool FileSystemManager::exists(
    const String& path
)
{
    return FILESYSTEM.exists(path.c_str());
}

bool FileSystemManager::remove(
    const String& path
)
{
    return FILESYSTEM.remove(path.c_str());
}

fs::FS& FileSystemManager::fs()
{
    return FILESYSTEM;
}

void FileSystemManager::printInfo()
{
    size_t totalBytes =
        FILESYSTEM.totalBytes();

    size_t usedBytes =
        FILESYSTEM.usedBytes();

    size_t freeBytes =
        totalBytes - usedBytes;

    Serial.printf(
        "[FileSystem] Total : %u KB\n",
        totalBytes / 1024
    );

    Serial.printf(
        "[FileSystem] Used  : %u KB\n",
        usedBytes / 1024
    );

    Serial.printf(
        "[FileSystem] Free  : %u KB\n",
        freeBytes / 1024
    );

    File root = FILESYSTEM.open("/");

    File file = root.openNextFile();

    while (file)
    {
        Serial.printf(
            "[FileSystem] File: %s (%u bytes)\n",
            file.name(),
            file.size()
        );

        file = root.openNextFile();
    }
}