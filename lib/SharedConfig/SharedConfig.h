#ifndef SHARED_CONFIG_H
#define SHARED_CONFIG_H

#include <Arduino.h>
#include "Logger.h"
// =============================================================================
// MiraiPanel Shared Configuration
// =============================================================================
// This file contains all shared constants and macros that need to be
// accessible across all library modules.
// =============================================================================


// -----------------------------------------------------------------------------
// Firmware Version
// -----------------------------------------------------------------------------
#define FW_VERSION "1.0.0-preview.2"

// -----------------------------------------------------------------------------
// Display Configuration
// -----------------------------------------------------------------------------
#define DISPLAY_WIDTH           792
#define DISPLAY_HEIGHT          272

#define DEFAULT_WEATHER_CITY    "川崎市"

// Refresh settings
#define REFRESH_INTERVAL_MINUTES    10
#define FULL_REFRESH_EVERY_N        6

// -----------------------------------------------------------------------------
// Global Layout
// -----------------------------------------------------------------------------
#define HEADER_HEIGHT           60
#define MODULE_START_Y          95

// -----------------------------------------------------------------------------
// Graph history
#define GRAPH_HISTORY_POINTS    36

// -----------------------------------------------------------------------------
// Network Configuration
// -----------------------------------------------------------------------------
#define DEFAULT_WIFI_SSID       ""
#define DEFAULT_WIFI_PASSWORD   ""

#define WIFI_CONNECT_TIMEOUT_MS     30000
#define HTTP_TIMEOUT_MS             15000
#define NTP_UPDATE_INTERVAL_MS      3600000

// NTP server
#define NTP_SERVER              "pool.ntp.org"
#define DEFAULT_TIMEZONE_OFFSET 9

// -----------------------------------------------------------------------------
// OTA Update Configuration
// -----------------------------------------------------------------------------
#define OTA_HOSTNAME            "miraipanel"
// OTA password is supplied by the local config.json, never by source code.
#define OTA_PORT                3232

// -----------------------------------------------------------------------------
// Stale Data Thresholds
// -----------------------------------------------------------------------------
#define STALE_THRESHOLD_MINUTES     30
#define OFFLINE_RETRY_SECONDS       60

// -----------------------------------------------------------------------------
// Memory Configuration
// -----------------------------------------------------------------------------
#define JSON_DOC_SIZE               8192

// -----------------------------------------------------------------------------
// File Paths (SPIFFS)
// -----------------------------------------------------------------------------
#define CONFIG_FILE_PATH        "/config.json"
#define STATE_FILE_PATH         "/state.dat"

// -----------------------------------------------------------------------------
// Debug Configuration
// -----------------------------------------------------------------------------
#define SERIAL_BAUD_RATE        115200

// Define ENABLE_DEBUG_OUTPUT in platformio.ini build_flags if you want debug
#ifndef ENABLE_DEBUG_OUTPUT
#define ENABLE_DEBUG_OUTPUT     1
#endif

// -----------------------------------------------------------------------------
// In-memory log ring buffer (accessible via /logs endpoint)
// -----------------------------------------------------------------------------
#define LOG_BUFFER_LINES    64
#define LOG_LINE_MAX_LEN    120

struct LogBuffer {
    char lines[LOG_BUFFER_LINES][LOG_LINE_MAX_LEN];
    int  head;   // next write position
    int  count;  // total lines stored (capped at LOG_BUFFER_LINES)
};

extern LogBuffer gLogBuffer;

inline void logWrite(const char* msg) {
    int idx = gLogBuffer.head % LOG_BUFFER_LINES;
    strncpy(gLogBuffer.lines[idx], msg, LOG_LINE_MAX_LEN - 1);
    gLogBuffer.lines[idx][LOG_LINE_MAX_LEN - 1] = '\0';
    gLogBuffer.head = (gLogBuffer.head + 1) % LOG_BUFFER_LINES;
    if (gLogBuffer.count < LOG_BUFFER_LINES) gLogBuffer.count++;
}

inline void logWritef(const char* fmt, ...) {
    char buf[LOG_LINE_MAX_LEN];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    logWrite(buf);
}

#define LOG(msg)            do { logWrite(msg);        Serial.println(msg); } while(0)
#define LOGF(fmt, ...)      do { logWritef(fmt, ##__VA_ARGS__); Serial.printf(fmt "\n", ##__VA_ARGS__); } while(0)

#if ENABLE_DEBUG_OUTPUT
    #define DEBUG_PRINT(x)      Serial.print(x)
    #define DEBUG_PRINTLN(x) \
        addLog(String(x))

    #define DEBUG_PRINTF(...) \
        addLogf(__VA_ARGS__)

#else
    #define DEBUG_PRINT(x)
    #define DEBUG_PRINTLN(x)
    #define DEBUG_PRINTF(...)

#endif

// -----------------------------------------------------------------------------
// Debug Server Configuration
// -----------------------------------------------------------------------------
// Enable debug web server with screenshot capability
// Set to 0 to completely remove debug server and shadow buffer (saves 27KB RAM + 7KB flash)
#ifndef ENABLE_DEBUG_SERVER
#define ENABLE_DEBUG_SERVER     1
#endif

#endif // SHARED_CONFIG_H
