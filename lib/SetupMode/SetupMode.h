#pragma once

#include "BleSetup.h"
#include "Panel.h"
#include "Settings.h"

#include <DNSServer.h>
#include <WebServer.h>

// First-time setup: a password-protected access point with a settings page,
// and the same settings over Bluetooth. The secrets are new on every start and
// appear only on the screen, so only someone who can see it can use them.
class SetupMode
{
public:
    explicit SetupMode(Settings& settings) : _settings(settings) {}

    void begin(Panel& panel);
    void poll();
    void end();

    bool active() const { return _active; }

    // Someone is using the setup; reconnecting now would disturb them.
    bool inUse() const;

    // Settings were stored; restart to use them.
    bool finished() const { return _finished; }

private:
    void scanNetworks();
    void startAccessPoint(const String& password);
    void sendFile(const char* file, const char* type);
    void sendOptions();
    void receiveSettings();
    void receiveBleSettings(const String& message);

    Settings& _settings;
    WebServer _http{80};
    DNSServer _dns;
    BleSetup _ble;
    String _networks = "[]"; // JSON list of names found nearby
    bool _active = false;
    bool _finished = false;
    bool _occupied = false;
    unsigned long _usedAt = 0;
};
