#pragma once

#include <Arduino.h>

// Messages go to the serial port. The most recent ones stay in RAM so the
// web console can show them.
namespace AppLog
{
void line(const char* format, ...) __attribute__((format(printf, 1, 2)));

// All retained messages, oldest first, one numbered message per line.
String history();
}
