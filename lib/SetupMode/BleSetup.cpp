#include "BleSetup.h"

#include "AppLog.h"
#include "Version.h"

#include <ArduinoJson.h>
#include <BLE2902.h>
#include <BLEDevice.h>

#include <atomic>
#include <mutex>

static const char* const ServiceId = "7e57a000-4f9b-4b85-9b25-2c3f8f2d7001";
static const char* const ConfigId = "7e57a001-4f9b-4b85-9b25-2c3f8f2d7001";
static const char* const StatusId = "7e57a002-4f9b-4b85-9b25-2c3f8f2d7001";

static constexpr int MaxFailures = 5;

namespace
{
std::mutex guard;
std::string received; // protected by guard
std::atomic<bool> peerConnected{false};
std::atomic<int> failures{0};
BLECharacteristic* status = nullptr;
bool running = false;

struct : BLECharacteristicCallbacks
{
    void onWrite(BLECharacteristic* source) override
    {
        const std::string value = source->getValue();
        const std::lock_guard<std::mutex> lock(guard);
        received = value;
    }
} configEvents;

struct : BLEServerCallbacks
{
    void onConnect(BLEServer*) override { peerConnected = true; }
    void onDisconnect(BLEServer*) override
    {
        peerConnected = false;
        if (failures < MaxFailures) BLEDevice::startAdvertising();
    }
} serverEvents;

struct : BLESecurityCallbacks
{
    bool onSecurityRequest() override { return failures < MaxFailures; }
    void onAuthenticationComplete(esp_ble_auth_cmpl_t result) override
    {
        if (!result.success) ++failures;
    }
    // The device only displays its number; it never enters or confirms one.
    uint32_t onPassKeyRequest() override { return 0; }
    bool onConfirmPIN(uint32_t) override { return false; }
    void onPassKeyNotify(uint32_t) override {}
} securityEvents;
}

void BleSetup::begin(uint32_t passkey)
{
    if (running) return;
    running = true;

    BLEDevice::init(DeviceName);
    BLEDevice::setSecurityCallbacks(&securityEvents);

    BLESecurity security;
    security.setStaticPIN(passkey);
    security.setAuthenticationMode(ESP_LE_AUTH_REQ_SC_MITM);

    BLEServer* server = BLEDevice::createServer();
    server->setCallbacks(&serverEvents);
    BLEService* service = server->createService(ServiceId);

    status = service->createCharacteristic(StatusId,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
    status->addDescriptor(new BLE2902());

    BLECharacteristic* config =
        service->createCharacteristic(ConfigId, BLECharacteristic::PROPERTY_WRITE);
    config->setAccessPermissions(ESP_GATT_PERM_WRITE_ENC_MITM);
    config->setCallbacks(&configEvents);

    setStatus("ready", "waiting");
    service->start();

    BLEDevice::getAdvertising()->addServiceUUID(ServiceId);
    BLEDevice::getAdvertising()->setScanResponse(true);
    BLEDevice::startAdvertising();
    AppLog::line("[BLE] Ready for setup");
}

void BleSetup::end()
{
    if (!running) return;
    running = false;
    status = nullptr;
    BLEDevice::deinit(false);
    peerConnected = false;
    AppLog::line("[BLE] Stopped");
}

bool BleSetup::takeMessage(String& json)
{
    const std::lock_guard<std::mutex> lock(guard);
    if (received.empty()) return false;
    json = received.c_str();
    received.clear();
    return true;
}

void BleSetup::setStatus(const char* state, const char* message)
{
    if (!status) return;
    JsonDocument json;
    json["ble"] = state;
    json["message"] = message;
    json["firmware"] = MIRAI_VERSION;
    std::string text;
    serializeJson(json, text);
    status->setValue(text);
    if (peerConnected) status->notify();
}

bool BleSetup::connected() const { return peerConnected; }
bool BleSetup::tooManyFailures() const { return failures >= MaxFailures; }
