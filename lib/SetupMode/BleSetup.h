#pragma once

#include <Arduino.h>

// Bluetooth LE service that accepts settings as JSON. Writing needs pairing
// with the six-digit number shown on the screen.
//
// Callbacks run in the Bluetooth task, so they only store what arrived.
// The main loop collects it with takeMessage().
class BleSetup
{
public:
    static constexpr const char* DeviceName = "MiraiPanel";

    void begin(uint32_t passkey);
    void end();

    bool takeMessage(String& json);
    void setStatus(const char* state, const char* message);

    bool connected() const;

    // Wrong numbers narrow down the right one, so only a few are allowed.
    bool tooManyFailures() const;
};
