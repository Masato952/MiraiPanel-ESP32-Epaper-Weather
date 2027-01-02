#include "DebugServer.h"
#include "DisplayManager.h"
#include "FileSystemManager.h"
#include "CityMap.h"

#include <SharedConfig.h>
#include <WiFi.h>

DebugServer::DebugServer(uint16_t port)
    : _server(port), _display(nullptr), _running(false)
{}

void DebugServer::begin(DisplayManager* display,ConfigManager* config) {
    _display = display;
    _config = config;
    // Register HTTP handlers
    _server.on("/", [this]() { handleRoot(); });
    //-------------main page-------------
    _server.on("/main.css", [this]()
    {
        handleFile(
            "/web/main.css",
            "text/css"
        );
    });
    _server.on("/main.js", [this]()
    {
        handleFile(
            "/web/main.js",
            "application/javascript"
        );
    });
    //-------------config page-------------
    _server.on("/config", [this]()
    {
        handleConfig();
    });

    _server.on("/update", HTTP_POST, [this]()
    {
        handleUpdate();
    });

    //-------------logs page-------------
    _server.on("/logs.css", [this]()
    {
        handleFile(
            "/web/logs.css",
            "text/css"
        );
    });

    _server.on("/logs.js", [this]()
    {
        handleFile(
            "/web/logs.js",
            "application/javascript"
        );
    });

    _server.on("/settings", [this]()
    {
        handleSettingsPage();
    });

    _server.on("/settings.js", [this]()
    {
        handleFile(
            "/web/settings.js",
            "application/javascript"
        );
    });
    _server.on("/screenshot", [this]() { handleScreenshot(); });
    _server.on("/logs", [this]() { handleLogs(); });
    _server.onNotFound([this]() { handleNotFound(); });

    const char* headerKeys[] = {"X-MiraiPanel-Request"};
    _server.collectHeaders(headerKeys, 1);
    _server.begin();
    _running = true;

    DEBUG_PRINTF(
        "[DebugServer] Started on port 80\n"
    );

    DEBUG_PRINTF(
        "[DebugServer] Access at: http://%s/\n",
        WiFi.localIP().toString().c_str()
    );
}

bool DebugServer::requireAuth()
{
    if (_config && _config->getWebPassword().length() >= 12 &&
        _server.authenticate("admin", _config->getWebPassword().c_str())) {
        _server.sendHeader("Cache-Control", "no-store");
        return true;
    }
    _server.requestAuthentication();
    return false;
}

void DebugServer::handleFile(
    const char* path,
    const char* contentType
)
{
    if (!requireAuth()) return;
    File file =
        FILESYSTEM.open(path, "r");

    if (!file)
    {
        _server.send(
            404,
            "text/plain",
            "File not found"
        );

        return;
    }

    _server.streamFile(
        file,
        contentType
    );

    file.close();
}

void DebugServer::handleClient() {
    if (_running) {
        _server.handleClient();
    }
}

void DebugServer::handleRoot()
{
    if (!requireAuth()) return;
    File file =
        FILESYSTEM.open(
            "/web/main.html",
            "r"
        );

    if (!file)
    {
        _server.send(
            404,
            "text/plain",
            "main.html not found"
        );

        return;
    }

    _server.streamFile(
        file,
        "text/html"
    );

    file.close();
}

void DebugServer::handleScreenshot() {
    if (!requireAuth()) return;
    if (!_display) {
        _server.send(500, "text/plain", "Display manager not initialized");
        return;
    }

    sendBMPImage();
}

void DebugServer::handleLogs()
{
    if (_server.hasArg("raw"))
    {
        if (!requireAuth()) return;
        String out;

        out.reserve(
            LOG_BUFFER_LINES *
            LOG_LINE_MAX_LEN
        );

        int total =
            gLogBuffer.count;

        int start =
            (gLogBuffer.head - total + LOG_BUFFER_LINES)
            % LOG_BUFFER_LINES;

        for (int i = 0; i < total; i++)
        {
            int idx =
                (start + i)
                % LOG_BUFFER_LINES;

            out += String(i + 1);

            out += ": ";

            out += gLogBuffer.lines[idx];

            out += "\n";
        }

        if (total == 0)
        {
            out =
                "(no log entries yet)";
        }

        _server.send(
            200,
            "text/plain",
            out
        );
    }
    else
    {
        handleFile(
            "/web/logs.html",
            "text/html"
        );
    }
}

void DebugServer::handleSettingsPage()
{
    handleFile(
        "/web/settings.html",
        "text/html"
    );
}

void DebugServer::handleConfig()
{
    if (!requireAuth()) return;
    JsonDocument doc;
    doc["wifi_ssid"] = _config->getWiFiSSID();
    doc["weather_city"] = _config->getWeatherCity();
    doc["refresh_interval"] = _config->getRefreshInterval();
    doc["full_refresh_every_n"] = _config->getFullRefreshEveryN();
    doc["timezone_offset"] = _config->getTimezoneOffset();
    String json;
    serializeJson(doc, json);

    _server.send(
        200,
        "application/json",
        json
    );
}

void DebugServer::handleUpdate()
{
    if (!requireAuth()) return;
    // Require a same-origin UI request (cross-origin callers cannot set this without CORS).
    if (_server.header("X-MiraiPanel-Request") != "settings") {
        _server.send(403, "text/plain", "Forbidden");
        return;
    }
    // Keep the live configuration unchanged if persistence fails.
    ConfigManager next = *_config;
    String ssid = _server.hasArg("wifi_ssid")
        ? _server.arg("wifi_ssid") : next.getWiFiSSID();
    String password = _server.arg("wifi_password");
    if (password.isEmpty()) {
        password = next.getWiFiPassword();
    }
    next.setWiFiCredentials(ssid, password);

    if (_server.hasArg("weather_city")) {
        String city = _server.arg("weather_city");
        city.trim();

        String officeCode;
        switch (CityMap::findOffice(city, officeCode)) {
            case CityMap::Result::FOUND:
                break;
            case CityMap::Result::NOT_FOUND:
                _server.send(400, "text/plain; charset=utf-8",
                    "City not found: " + city + "\nUse the full Japanese name, for example 川崎市.");
                return;
            default:
                _server.send(500, "text/plain", "City list could not be read");
                return;
        }
        next.setWeatherCity(city);
    }
    if (_server.hasArg("refresh_interval")) {
        next.setRefreshInterval(_server.arg("refresh_interval").toInt());
    }
    if (_server.hasArg("full_refresh_every_n")) {
        next.setFullRefreshEveryN(_server.arg("full_refresh_every_n").toInt());
    }
    if (_server.hasArg("timezone_offset")) {
        next.setTimezoneOffset(_server.arg("timezone_offset").toInt());
    }

    if (!next.save()) {
        _server.send(500, "text/plain", "Save failed");
        return;
    }
    *_config = next;
    if (_server.hasArg("weather_city")) {
        _pendingRefresh = true;
    }

    _server.send(
        200,
        "text/plain",
        "OK"
    );
}

bool DebugServer::hasPendingRefresh() const
{
    return _pendingRefresh;
}

void DebugServer::clearPendingRefresh()
{
    _pendingRefresh = false;
}

void DebugServer::handleNotFound() {
    _server.send(404, "text/plain", "Not Found");
}

void DebugServer::sendBMPImage() {
    // BMP file format for monochrome 792x272 image
    const int width = DISPLAY_WIDTH;
    const int height = DISPLAY_HEIGHT;
    const int rowSize = ((width + 31) / 32) * 4;  // Row size must be multiple of 4 bytes
    const int imageSize = rowSize * height;
    const int fileSize = 62 + imageSize;  // 62 bytes header + image data

    // Send HTTP headers
    _server.setContentLength(fileSize);
    _server.send(200, "image/bmp", "");

    WiFiClient client = _server.client();

    // BMP file header (14 bytes)
    uint8_t bmpFileHeader[14] = {
        'B', 'M',                    // Signature
        fileSize & 0xFF, (fileSize >> 8) & 0xFF, (fileSize >> 16) & 0xFF, (fileSize >> 24) & 0xFF,  // File size
        0, 0, 0, 0,                  // Reserved
        62, 0, 0, 0                  // Pixel data offset
    };
    client.write(bmpFileHeader, 14);

    // BMP info header (40 bytes)
    uint8_t bmpInfoHeader[40] = {
        40, 0, 0, 0,                 // Header size
        width & 0xFF, (width >> 8) & 0xFF, (width >> 16) & 0xFF, (width >> 24) & 0xFF,  // Width
        height & 0xFF, (height >> 8) & 0xFF, (height >> 16) & 0xFF, (height >> 24) & 0xFF,  // Height
        1, 0,                        // Color planes
        1, 0,                        // Bits per pixel (1-bit monochrome)
        0, 0, 0, 0,                  // Compression (none)
        imageSize & 0xFF, (imageSize >> 8) & 0xFF, (imageSize >> 16) & 0xFF, (imageSize >> 24) & 0xFF,  // Image size
        0, 0, 0, 0,                  // X pixels per meter
        0, 0, 0, 0,                  // Y pixels per meter
        2, 0, 0, 0,                  // Colors in palette
        0, 0, 0, 0                   // Important colors
    };
    client.write(bmpInfoHeader, 40);

    // Color palette (8 bytes: white, black)
    uint8_t palette[8] = {
        255, 255, 255, 0,  // White
        0, 0, 0, 0         // Black
    };
    client.write(palette, 8);

    // Get shadow buffer from display manager
    const uint8_t* buffer = _display->getBuffer();

    if (!buffer) {
        client.println("Error: Shadow buffer not available");
        return;
    }

    // Write pixel data (bottom-up, BMP format)
    uint8_t rowBuffer[rowSize];
    for (int y = height - 1; y >= 0; y--) {
        memset(rowBuffer, 0, rowSize);

        // Copy row data (1 bit per pixel, packed into bytes)
        int bufferRowOffset = y * ((width + 7) / 8);
        int bytesPerRow = (width + 7) / 8;

        for (int x = 0; x < bytesPerRow; x++) {
            // Invert bits (GxEPD2: 1=white, BMP: 0=white)
            rowBuffer[x] = ~buffer[bufferRowOffset + x];
        }

        client.write(rowBuffer, rowSize);
    }
}
