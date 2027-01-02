#include <Arduino.h>
#include <WiFi.h>
#include "esp_ota_ops.h"

#include <SharedConfig.h>
#include <Pins.h>

#include "DisplayManager.h"
#include "ConfigManager.h"
#include "NetworkManager.h"
#include "OTAManager.h"
#include "DebugServer.h"
#include "WeatherModule.h"
#include "WeatherRenderer.h"
#include "GraphRenderer.h"

#include <Fonts/Picopixel.h>
// ============================================================================
// Global Objects
// ============================================================================
LogBuffer gLogBuffer = {};
DisplayManager  displayManager;
ConfigManager   config;
NetworkManager  network;
OTAManager      otaManager;
DebugServer     debugServer;
WeatherModule   weatherModule;
WeatherRenderer weatherRenderer;
GraphRenderer graph;

bool servicesStarted = false;
bool lastFetchOk = false;

// ============================================================================
// Forward Declarations
// ============================================================================

void initializeSystem();
void printBootInfo();
void printOTAInfo();

void startNetworkServices();
void maintainNetwork();

void fetchAllData();
void renderDisplay();
void enterDeepSleep();

// ============================================================================
// Setup
// ============================================================================

void setup() {

    Serial.begin(SERIAL_BAUD_RATE);
    delay(3000);

    initializeSystem();
    fetchAllData();
    renderDisplay();
    DEBUG_PRINTLN("\n[MainTask] Deep sleep disabled - running in continuous mode");

}

// ============================================================================
// Main Loop
// ============================================================================

void loop()
{
    // OTA handler must run continuously

    if (config.getOTAPassword().length() >= 12) otaManager.handle();

    debugServer.handleClient();

    maintainNetwork();

    // ====================================
    // Settings-triggered refresh
    // ====================================

    if (debugServer.hasPendingRefresh())
    {
        Serial.println(
            "[System] Refresh requested"
        );

        debugServer.clearPendingRefresh();

        fetchAllData();

        renderDisplay();
    }

    // ====================================
    // Periodic refresh
    // ====================================

    static unsigned long lastUpdate = 0;

    unsigned long refreshInterval =
        max(1, config.getRefreshInterval()) *
        60 *
        1000UL;

    if (
        millis() - lastUpdate >=
        refreshInterval
    )
    {
        fetchAllData();

        renderDisplay();

        lastUpdate = millis();
    }

    delay(100);
}

// ============================================================================
// Initialize System
// ============================================================================

void initializeSystem() {
    printBootInfo();
    printOTAInfo();

    displayManager.begin();
    FileSystemManager::begin(true);
    config.load();
    Serial.println("[MainTask] Network Init");
    network.setCredentials(config.getWiFiSSID(), config.getWiFiPassword());
    if (network.connect(WIFI_CONNECT_TIMEOUT_MS,config.getTimezoneOffset())) {
        startNetworkServices();
    } else {
        Serial.println("[WiFi] Connection FAILED");
    }
    weatherModule.begin(&config);

}

// ============================================================================
// Network Services and Reconnection
// ============================================================================

void startNetworkServices()
{
    if (config.getOTAPassword().length() >= 12) {
        otaManager.begin(OTA_HOSTNAME, config.getOTAPassword().c_str(), OTA_PORT);
    }
    if (config.getWebPassword().length() >= 12) {
        debugServer.begin(&displayManager, &config);
    }
    servicesStarted = true;
}

void maintainNetwork()
{
    static bool wasConnected = servicesStarted;
    static unsigned long lastAttempt = millis();

    if (!network.isConnected())
    {
        if (wasConnected)
        {
            Serial.println("[WiFi] Connection lost");
            wasConnected = false;
            lastAttempt = millis();
        }
        else if (millis() - lastAttempt >= OFFLINE_RETRY_SECONDS * 1000UL)
        {
            Serial.println("[WiFi] Retrying connection");
            network.startConnect();
            lastAttempt = millis();
        }
        return;
    }

    if (wasConnected) return;

    wasConnected = true;
    Serial.printf(
        "[WiFi] Connected: %s\n",
        network.getIPAddress().toString().c_str()
    );

    if (!servicesStarted)
    {
        network.syncTime(config.getTimezoneOffset());
        startNetworkServices();
    }

    // Redraw only when the screen is missing data, to spare the panel.
    if (!lastFetchOk)
    {
        fetchAllData();
        renderDisplay();
    }
}

// ============================================================================
// Print Boot Info
// ============================================================================

void printBootInfo()
{
    Serial.println();

    Serial.println("[System] MiraiPanel Boot");

    Serial.printf(
        "[System] Firmware Version: %s\n",
        FW_VERSION
    );
}

// ============================================================================
// Print OTA Info
// ============================================================================

void printOTAInfo()
{
    const esp_partition_t* running =
        esp_ota_get_running_partition();

    Serial.printf(
        "[OTA] Running partition: %s\n",
        running->label
    );

    Serial.printf(
        "[OTA] Address: 0x%08X\n",
        running->address
    );

    Serial.printf(
        "[OTA] Size: %u bytes\n",
        running->size
    );
}


void fetchAllData()
{
    lastFetchOk =
        network.isConnected() &&
        weatherModule.fetchWeatherData() ==
            WeatherModule::FetchResult::SUCCESS;
}

void renderDisplay()
{
    // Start with a full frame, then use N - 1 partial updates per cycle.
    static int framesInCycle = 0;
    if (framesInCycle == 0 || framesInCycle >= max(1, config.getFullRefreshEveryN())) {
        displayManager.setFullRefreshMode();
        framesInCycle = 0;
    } else {
        displayManager.setPartialRefreshMode();
    }
    ++framesInCycle;

    displayManager.beginRender();

    displayManager.clear();

    WeatherData data = weatherModule.getData();
    data.wifiText = network.getWiFiStatusText();

    weatherRenderer.render(
        displayManager,
        data
    );

    displayManager.endRender();

    displayManager.hibernate();
}

void enterDeepSleep()
{
    int sleepSeconds =
        config.getRefreshInterval() * 60;

    network.disconnect();

    esp_sleep_enable_timer_wakeup(
        sleepSeconds * 1000000ULL
    );

    esp_deep_sleep_start();
}
