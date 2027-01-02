#pragma once

#include <Arduino.h>

// Firmware updates over the local network (espota, port 3232).
namespace OtaUpdate
{
void begin(const String& password);
void poll();
}
