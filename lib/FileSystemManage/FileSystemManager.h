#ifndef FILESYSTEM_MANAGER_H
#define FILESYSTEM_MANAGER_H

#include <Arduino.h>

#if 1
    #include <LittleFS.h>
    #define FILESYSTEM LittleFS
#else
    #include <SPIFFS.h>
    #define FILESYSTEM SPIFFS
#endif

class FileSystemManager
{
public:

    static bool begin(
        bool formatOnFail = true
    );

    // const char* versions
    static File open(
        const char* path,
        const char* mode = "r"
    );

    static bool exists(
        const char* path
    );

    static bool remove(
        const char* path
    );

    // String versions
    static File open(
        const String& path,
        const char* mode = "r"
    );

    static bool exists(
        const String& path
    );

    static bool remove(
        const String& path
    );

    static fs::FS& fs();
    static void printInfo();
};

#endif