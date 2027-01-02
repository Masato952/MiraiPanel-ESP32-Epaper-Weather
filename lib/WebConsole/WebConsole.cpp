#include "WebConsole.h"

#include "AppLog.h"
#include "SettingsForm.h"
#include "Version.h"

#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <LittleFS.h>

// Browsers do not let other sites add this header without permission.
static const char* const RequestHeader = "X-MiraiPanel-Request";

static const struct
{
    const char* path;
    const char* file;
    const char* type;
} StaticFiles[] = {
    {"/", "/web/screen.html", "text/html"},
    {"/settings", "/web/settings.html", "text/html"},
    {"/settings.js", "/web/settings.js", "application/javascript"},
    {"/live.js", "/web/live.js", "application/javascript"},
    {"/style.css", "/web/style.css", "text/css"},
};

void WebConsole::begin()
{
    for (const auto& item : StaticFiles)
        _http.on(item.path, HTTP_GET, [this, &item] {
            if (authorized()) sendFile(item.file, item.type);
        });

    route("/config", HTTP_GET, &WebConsole::sendSettings);
    route("/update", HTTP_POST, &WebConsole::receiveSettings);
    route("/logs", HTTP_GET, &WebConsole::sendLog);
    route("/screenshot", HTTP_GET, &WebConsole::sendScreenshot);
    _http.onNotFound([this] { _http.send(404, "text/plain", "No such page"); });

    const char* headers[] = {RequestHeader};
    _http.collectHeaders(headers, 1);
    _http.begin();
    _active = true;

    if (MDNS.begin(MIRAI_HOSTNAME)) MDNS.addService("http", "tcp", 80);
    AppLog::line("[Web] Ready at http://" MIRAI_HOSTNAME ".local/");
}

void WebConsole::poll()
{
    if (_active) _http.handleClient();
}

bool WebConsole::takeSettingsChanged()
{
    const bool changed = _settingsChanged;
    _settingsChanged = false;
    return changed;
}

void WebConsole::route(const char* path, HTTPMethod method, Action action)
{
    _http.on(path, method, [this, action] {
        if (authorized()) (this->*action)();
    });
}

bool WebConsole::authorized()
{
    if (_settings.webEnabled() &&
        _http.authenticate("admin", _settings.webPassword.c_str()))
    {
        _http.sendHeader("Cache-Control", "no-store");
        return true;
    }
    _http.requestAuthentication();
    return false;
}

void WebConsole::sendFile(const char* file, const char* type)
{
    File content = LittleFS.open(file);
    if (content)
        _http.streamFile(content, type);
    else
        _http.send(404, "text/plain", "Web files are missing; run uploadfs");
}

void WebConsole::sendLog()
{
    if (_http.hasArg("raw"))
        _http.send(200, "text/plain; charset=utf-8", AppLog::history());
    else
        sendFile("/web/logs.html", "text/html");
}

void WebConsole::sendSettings()
{
    // Passwords are never sent back.
    JsonDocument json;
    json["wifi_ssid"] = _settings.wifiName;
    json["weather_city"] = _settings.city;
    json["refresh_interval"] = _settings.refreshMinutes;
    json["full_refresh_every_n"] = _settings.fullRefreshEvery;
    json["timezone_offset"] = _settings.utcOffsetHours;

    String body;
    serializeJson(json, body);
    _http.send(200, "application/json", body);
}

void WebConsole::receiveSettings()
{
    if (_http.header(RequestHeader) != "settings")
    {
        _http.send(403, "text/plain", "Use the settings page");
        return;
    }

    const auto read = [this](const char* field, String& value) {
        if (!_http.hasArg(field)) return false;
        value = _http.arg(field);
        return true;
    };
    const auto result = SettingsForm::apply(read, _settings, false);
    if (result.ok()) _settingsChanged = true;
    _http.send(result.status, "text/plain; charset=utf-8", result.message);
}

void WebConsole::sendScreenshot()
{
    // BMP rows are padded to four bytes. A negative height means the rows run
    // from top to bottom, the same order as the canvas.
    constexpr uint32_t stride = (Panel::RowBytes + 3) / 4 * 4;
    constexpr uint32_t pixelBytes = stride * Board::ScreenHeight;
    constexpr uint32_t headerBytes = 14 + 40 + 2 * 4;

    struct __attribute__((packed))
    {
        char magic[2] = {'B', 'M'};
        uint32_t fileBytes = headerBytes + pixelBytes;
        uint32_t reserved = 0;
        uint32_t pixelOffset = headerBytes;

        uint32_t infoBytes = 40;
        int32_t width = Board::ScreenWidth;
        int32_t height = -Board::ScreenHeight;
        uint16_t planes = 1;
        uint16_t bitsPerPixel = 1;
        uint32_t compression = 0;
        uint32_t imageBytes = pixelBytes;
        int32_t pixelsPerMeter[2] = {0, 0};
        uint32_t colors = 2;
        uint32_t importantColors = 0;

        uint32_t palette[2] = {0x000000, 0xFFFFFF}; // 0 black, 1 white
    } header;
    static_assert(sizeof(header) == headerBytes, "BMP header layout");

    _http.setContentLength(sizeof(header) + pixelBytes);
    _http.send(200, "image/bmp", "");
    _http.sendContent(reinterpret_cast<const char*>(&header), sizeof(header));

    // Send several rows per packet.
    constexpr int batch = 14;
    static uint8_t rows[batch * stride];
    for (int y = 0; y < Board::ScreenHeight; y += batch)
    {
        const int count = min(batch, Board::ScreenHeight - y);
        memset(rows, 0, sizeof(rows));
        for (int i = 0; i < count; ++i)
            memcpy(rows + i * stride, _panel.row(y + i), Panel::RowBytes);
        _http.sendContent(reinterpret_cast<const char*>(rows), count * stride);
    }
}
