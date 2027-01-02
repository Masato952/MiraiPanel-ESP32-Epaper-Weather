#include "AppLog.h"
#include "FileSystemManager.h"
#include "OtaUpdate.h"
#include "Panel.h"
#include "ReportTime.h"
#include "Settings.h"
#include "SetupMode.h"
#include "Version.h"
#include "WeatherModule.h"
#include "WeatherRenderer.h"
#include "WebConsole.h"
#include "WifiLink.h"

static Settings settings;
static Panel panel;
static WifiLink wifi;
static WeatherModule weather;
static WeatherRenderer renderer;
static WebConsole web(settings, panel);
static SetupMode setupMode(settings);

static bool servicesRunning = false;
static bool forecastCurrent = false;
static unsigned long refreshedAt = 0;

// Fetches the forecast if possible and always redraws the screen.
static void refreshScreen()
{
    static int partialsLeft = 0;
    static bool hadBanner = false;

    forecastCurrent = wifi.isUp() && weather.update(settings.city);
    weather.arrangeDays();
    const bool outdated = weather.outdated();
    renderer.render(panel, weather.data(), wifi.signalText(),
        settings.webEnabled() ? wifi.address() : String(), outdated);

    const bool banner = outdated || weather.data().reportDatetime.isEmpty();
    // A partial refresh would leave a shadow of the black banner.
    const bool full = partialsLeft <= 0 || banner != hadBanner;
    hadBanner = banner;
    partialsLeft = full ? settings.fullRefreshEvery - 1 : partialsLeft - 1;
    panel.show(full);
    refreshedAt = millis();
}

// These need a network, so they start with the first connection.
static void startServices()
{
    if (servicesRunning) return;
    servicesRunning = true;
    wifi.stayAwake();

    configTime(settings.utcOffsetHours * 3600, 0, "ntp.nict.jp", "pool.ntp.org");
    // The first screen needs today's date. Without it, the report's is used.
    for (const unsigned long start = millis();
        !ReportTime::clockIsSet(time(nullptr)) && millis() - start < 5000;)
        delay(50);

    if (settings.webEnabled()) web.begin();
    if (settings.otaEnabled()) OtaUpdate::begin(settings.otaPassword);
}

static void restart()
{
    AppLog::line("[System] Restarting with the new settings");
    const unsigned long start = millis();
    while (millis() - start < 2000) // let the last reply reach the phone
    {
        setupMode.poll();
        delay(10);
    }
    ESP.restart();
}

void setup()
{
    Serial.begin(115200);
    delay(3000); // time to open the serial monitor
    AppLog::line("[System] MiraiPanel %s", MIRAI_VERSION);

    panel.begin();
    FileSystemManager::begin(true);
    settings.load();

    // Offer setup if there is no connection. The saved network is still tried
    // in the background, because after a power cut the router may start later.
    wifi.begin(settings.wifiName, settings.wifiPassword);
    if (!wifi.waitUntilUp(settings.wifiName.isEmpty() ? 0 : 30000))
    {
        wifi.shareRadio(true);
        setupMode.begin(panel);
        wifi.postpone();
    }
}

void loop()
{
    if (setupMode.active())
    {
        setupMode.poll();
        if (setupMode.finished()) restart();
        if (setupMode.inUse()) wifi.postpone();
    }

    if (wifi.poll() == WifiLink::Event::Up)
    {
        if (setupMode.active())
        {
            setupMode.end();
            wifi.shareRadio(false);
        }
        startServices();
        // After a short dropout the screen is still right; spare the panel.
        if (!forecastCurrent) refreshScreen();
    }

    OtaUpdate::poll();
    web.poll();

    const unsigned long interval = max(1, settings.refreshMinutes) * 60000UL;
    const bool changed = web.takeSettingsChanged();
    if (changed && !wifi.uses(settings.wifiName, settings.wifiPassword)) restart();

    // The setup instructions stay on the screen until they are used.
    if (!setupMode.active() && (changed || millis() - refreshedAt >= interval))
        refreshScreen();

    delay(20);
}
