#include "SetupMode.h"

#include "AppLog.h"
#include "SettingsForm.h"
#include "SetupScreen.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WiFi.h>

static const char* const AccessPoint = "MiraiPanel-Setup";
static const char* const RequestHeader = "X-MiraiPanel-Request";
static const IPAddress Address(192, 168, 4, 1);

// A phone left connected must not keep the device offline for good.
static constexpr unsigned long IdleMs = 10 * 60 * 1000UL;

static String randomPassword()
{
    // Without characters that look alike on the screen.
    static const char letters[] = "abcdefghjkmnpqrstuvwxyz23456789";
    String text;
    for (int i = 0; i < 10; ++i) text += letters[random(sizeof(letters) - 1)];
    return text;
}

void SetupMode::begin(Panel& panel)
{
    _active = true;
    scanNetworks();

    // random() draws from the hardware generator while the radio is on.
    const String password = randomPassword();
    const uint32_t passkey = random(1000000);
    char passkeyText[7];
    snprintf(passkeyText, sizeof(passkeyText), "%06u", (unsigned)passkey);

    startAccessPoint(password);
    _ble.begin(passkey);

    SetupScreen::draw(panel, {_settings.wifiName, AccessPoint, password,
        "http://" + Address.toString() + "/", BleSetup::DeviceName, passkeyText});
    panel.show(true);
}

void SetupMode::scanNetworks()
{
    JsonDocument json;
    json.to<JsonArray>();
    const int count = WiFi.scanNetworks(); // strongest first
    AppLog::line("[Setup] Networks found: %d", count);
    for (int i = 0; i < count; ++i)
        if (!WiFi.SSID(i).isEmpty()) json.add(WiFi.SSID(i));
    WiFi.scanDelete();
    _networks = "";
    serializeJson(json, _networks);
}

void SetupMode::startAccessPoint(const String& password)
{
    WiFi.softAPConfig(Address, Address, IPAddress(255, 255, 255, 0));
    if (!WiFi.softAP(AccessPoint, password.c_str()))
    {
        AppLog::line("[Setup] Access point could not start");
        return;
    }

    // Every name leads here, which makes phones open the page by themselves.
    _dns.start(53, "*", Address);

    _http.on("/", HTTP_GET, [this] {
        _usedAt = millis();
        sendFile("/web/setup.html", "text/html");
    });
    _http.on("/setup.js", HTTP_GET,
        [this] { sendFile("/web/setup.js", "application/javascript"); });
    _http.on("/style.css", HTTP_GET,
        [this] { sendFile("/web/style.css", "text/css"); });
    _http.on("/options", HTTP_GET, [this] { sendOptions(); });
    _http.on("/save", HTTP_POST, [this] { receiveSettings(); });
    _http.onNotFound([this] {
        _http.sendHeader("Location", "http://" + Address.toString() + "/");
        _http.send(302, "text/plain", "");
    });
    const char* headers[] = {RequestHeader};
    _http.collectHeaders(headers, 1);
    _http.begin();
    AppLog::line("[Setup] Access point %s is up", AccessPoint);
}

void SetupMode::poll()
{
    if (!_active) return;

    _dns.processNextRequest();
    _http.handleClient();

    const bool occupied = WiFi.softAPgetStationNum() > 0 || _ble.connected();
    if (occupied && !_occupied) _usedAt = millis();
    _occupied = occupied;

    String message;
    if (_ble.takeMessage(message)) receiveBleSettings(message);
    if (_ble.tooManyFailures()) _ble.end();
}

void SetupMode::end()
{
    if (!_active) return;
    _active = false;
    _occupied = false;
    _ble.end();
    _dns.stop();
    _http.stop();
    WiFi.softAPdisconnect(true);
    AppLog::line("[Setup] Closed");
}

bool SetupMode::inUse() const
{
    return _active && _occupied && millis() - _usedAt < IdleMs;
}

void SetupMode::sendFile(const char* file, const char* type)
{
    _http.sendHeader("Cache-Control", "no-store");
    File content = LittleFS.open(file);
    if (content)
        _http.streamFile(content, type);
    else
        _http.send(404, "text/plain", "Web files are missing; run uploadfs");
}

void SetupMode::sendOptions()
{
    JsonDocument json;
    json["wifi_ssid"] = _settings.wifiName;
    json["weather_city"] = _settings.city;
    json["web_enabled"] = _settings.webEnabled();
    json["networks"] = serialized(_networks);

    String body;
    serializeJson(json, body);
    _http.sendHeader("Cache-Control", "no-store");
    _http.send(200, "application/json", body);
}

void SetupMode::receiveSettings()
{
    if (_http.header(RequestHeader) != "settings")
    {
        _http.send(403, "text/plain", "Use the settings page");
        return;
    }
    _usedAt = millis();

    const auto read = [this](const char* field, String& value) {
        if (!_http.hasArg(field)) return false;
        value = _http.arg(field);
        return true;
    };
    const auto result = SettingsForm::apply(read, _settings, true);
    _http.send(result.status, "text/plain; charset=utf-8", result.message);
    if (result.ok()) _finished = true;
}

void SetupMode::receiveBleSettings(const String& message)
{
    _usedAt = millis();

    JsonDocument json;
    if (deserializeJson(json, message) || !json.is<JsonObject>())
    {
        _ble.setStatus("error", "invalid_json");
        return;
    }

    const auto read = [&json](const char* field, String& value) {
        if (json[field].isNull()) return false;
        value = json[field].as<String>();
        return true;
    };
    const auto result = SettingsForm::apply(read, _settings, true);
    if (result.ok())
    {
        _ble.setStatus("saved", "config_saved");
        _finished = true;
    }
    else
        _ble.setStatus("error", result.message.c_str());
}
