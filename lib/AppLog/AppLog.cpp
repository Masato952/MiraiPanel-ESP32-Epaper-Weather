#include "AppLog.h"

#include <array>
#include <stdarg.h>

namespace
{
constexpr size_t Capacity = 64;
std::array<char[120], Capacity> messages;
size_t written = 0; // total since boot; the slot is written % Capacity
}

void AppLog::line(const char* format, ...)
{
    char full[256];
    va_list values;
    va_start(values, format);
    vsnprintf(full, sizeof(full), format, values);
    va_end(values);

    Serial.println(full);
    strlcpy(messages[written++ % Capacity], full, sizeof(messages[0]));
}

String AppLog::history()
{
    if (written == 0) return "(no log entries yet)";

    String text;
    const size_t first = written > Capacity ? written - Capacity : 0;
    for (size_t i = first; i < written; ++i)
    {
        text += i + 1;
        text += ": ";
        text += messages[i % Capacity];
        text += '\n';
    }
    return text;
}
