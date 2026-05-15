#include "Logger.h"

#include <stdarg.h>

#include <SharedConfig.h>

void addLog(
    const String& msg
)
{
    Serial.println(msg);

    strncpy(
        gLogBuffer.lines[gLogBuffer.head],
        msg.c_str(),
        LOG_LINE_MAX_LEN - 1
    );

    gLogBuffer.lines[gLogBuffer.head]
        [LOG_LINE_MAX_LEN - 1] = '\0';

    gLogBuffer.head =
        (gLogBuffer.head + 1)
        % LOG_BUFFER_LINES;

    if (
        gLogBuffer.count <
        LOG_BUFFER_LINES
    )
    {
        gLogBuffer.count++;
    }
}

void addLogf(
    const char* fmt,
    ...
)
{
    char buf[256];

    va_list args;

    va_start(args, fmt);

    vsnprintf(
        buf,
        sizeof(buf),
        fmt,
        args
    );

    va_end(args);

    addLog(String(buf));
}