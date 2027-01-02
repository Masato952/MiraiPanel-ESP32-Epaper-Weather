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

    bool isUp() const;
    String signalText() const;

private:
    void attempt();

    String _name;
    String _password;
    bool _reportedUp = false;
    unsigned long _attemptedAt = 0;
};
