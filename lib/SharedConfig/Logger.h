#pragma once

#include <Arduino.h>

void addLog(
    const String& msg
);

void addLogf(
    const char* fmt,
    ...
);