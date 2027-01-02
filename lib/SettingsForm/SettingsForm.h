#pragma once

#include "Settings.h"

#include <functional>

// Checks settings that arrive from a browser or over Bluetooth, so every way
// in follows the same rules.
namespace SettingsForm
{
// Returns false if the field was not sent.
using Reader = std::function<bool(const char* field, String& value)>;

struct Result
{
    int status; // HTTP status; 200 means accepted
    String message;
    bool ok() const { return status == 200; }
};

// Changes `settings` only if every field is acceptable. Blank passwords keep
// the current one, except that a new network without a password is an open one.
// `allowWebPassword` is for first-time setup, next to the device.
Result apply(const Reader& read, Settings& settings, bool allowWebPassword);
}
