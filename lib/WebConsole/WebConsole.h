#pragma once

#include "Panel.h"
#include "Settings.h"

#include <WebServer.h>

// Password-protected pages on the local network: screen, settings and log.
class WebConsole
{
public:
    WebConsole(Settings& settings, const Panel& panel)
        : _settings(settings), _panel(panel) {}

    void begin();
    void poll();

    // True once after settings were saved.
    bool takeSettingsChanged();

private:
    using Action = void (WebConsole::*)();

    void route(const char* path, HTTPMethod method, Action action);
    bool authorized();
    void sendFile(const char* file, const char* type);

    void sendSettings();
    void receiveSettings();
    void sendLog();
    void sendScreenshot();

    Settings& _settings;
    const Panel& _panel;
    WebServer _http{80};
    bool _active = false;
    bool _settingsChanged = false;
};
