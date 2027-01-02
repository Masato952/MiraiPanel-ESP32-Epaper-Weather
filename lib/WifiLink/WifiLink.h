#pragma once

#include <Arduino.h>

// Keeps the station connected. Call poll() from loop(); it retries on its own
// and reports each change once.
class WifiLink
{
public:
    enum class Event { None, Up, Down };

    void begin(const String& name, const String& password);
    bool waitUntilUp(unsigned long timeoutMs) const;
    Event poll();

    // While an access point shares the radio, only attempt() may use it: the
    // built-in reconnect would hop channels all the time.
    void shareRadio(bool shared);

    // Puts off the next attempt.
    void postpone() { _attemptedAt = millis(); }

    bool uses(const String& name, const String& password) const
    {
        return name == _name && password == _password;
    }

    bool isUp() const;
    String signalText() const;

private:
    void attempt();

    String _name;
    String _password;
    bool _reportedUp = false;
    unsigned long _attemptedAt = 0;
};
