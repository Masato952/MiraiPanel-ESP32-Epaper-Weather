#ifndef DEBUG_SERVER_H
#define DEBUG_SERVER_H

#include "ConfigManager.h"

#include <Arduino.h>
#include <WebServer.h>

// Forward declaration
class DisplayManager;

/**
 * DebugServer - HTTP server for development feedback
 *
 * Provides a web interface to view the current display framebuffer
 * in real-time without needing to physically check the e-paper display.
 */
class DebugServer {
public:
    DebugServer(uint16_t port = 80);

    // Initialize with reference to display manager
    void begin(
        DisplayManager* display,
        ConfigManager* config
    );

    // Process incoming requests (call in loop)
    void handleClient();

    // Check if server is running
    bool isRunning() const { return _running; }

    bool hasPendingRefresh() const;
    void clearPendingRefresh();
    

private:
    // HTTP request handlers
    void handleRoot();
    void handleScreenshot();
    void handleConfig();
    void handleUpdate();
    void handleLogs();
    void handleRawConfig();
    void handleSettingsPage();

    void handleNotFound();
    void handleFile(
        const char* path,
        const char* contentType
    );

    // Generate BMP image from framebuffer
    void sendBMPImage();

    WebServer _server;
    DisplayManager* _display;
    bool _running;
    ConfigManager* _config;
    bool _pendingRefresh = false;
};

#endif // DEBUG_SERVER_H
