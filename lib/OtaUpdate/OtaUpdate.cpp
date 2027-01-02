#include "OtaUpdate.h"

#include "AppLog.h"
#include "Version.h"

#include <ArduinoOTA.h>

static bool active = false;

static const char* describe(ota_error_t error)
{
    switch (error)
    {
        case OTA_AUTH_ERROR: return "wrong password";
        case OTA_BEGIN_ERROR: return "no room for the image";
        case OTA_CONNECT_ERROR: return "sender unreachable";
        case OTA_RECEIVE_ERROR: return "transfer interrupted";
        case OTA_END_ERROR: return "image rejected";
    }
    return "unknown error";
}

void OtaUpdate::begin(const String& password)
{
    ArduinoOTA.setHostname(MIRAI_HOSTNAME);
    ArduinoOTA.setPassword(password.c_str());
    ArduinoOTA.onStart([] { AppLog::line("[OTA] Receiving"); });
    ArduinoOTA.onEnd([] { AppLog::line("[OTA] Complete; restarting"); });
    ArduinoOTA.onError([](ota_error_t error) {
        AppLog::line("[OTA] Failed: %s", describe(error));
    });
    ArduinoOTA.begin();
    active = true;
    AppLog::line("[OTA] Ready");
}

void OtaUpdate::poll()
{
    if (active) ArduinoOTA.handle();
}
