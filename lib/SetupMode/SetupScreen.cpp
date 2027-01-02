#include "SetupScreen.h"

#include <qrcode.h>

static constexpr int QrLeft = 36;
static constexpr int QrTop = 44;
static constexpr int QrSize = 184;

// The QR library takes a plain function, so the target is kept here.
static Panel* qrTarget = nullptr;

static void drawQr(esp_qrcode_handle_t code)
{
    const int modules = esp_qrcode_get_size(code);
    const int scale = QrSize / modules;
    const int margin = (QrSize - modules * scale) / 2;
    for (int y = 0; y < modules; ++y)
        for (int x = 0; x < modules; ++x)
            if (esp_qrcode_get_module(code, x, y))
                qrTarget->block(QrLeft + margin + x * scale,
                    QrTop + margin + y * scale, scale, scale);
}

void SetupScreen::draw(Panel& panel, const Details& details)
{
    panel.erase();

    // Phones join the network straight from this code. The name and password
    // contain only letters, digits and hyphens, so nothing needs escaping.
    const String join =
        "WIFI:T:WPA;S:" + details.accessPoint + ";P:" + details.password + ";;";
    esp_qrcode_config_t config = ESP_QRCODE_CONFIG_DEFAULT();
    config.display_func = drawQr;
    config.max_qrcode_version = 6;
    config.qrcode_ecc_level = ESP_QRCODE_ECC_MED;
    qrTarget = &panel;
    esp_qrcode_generate(&config, join.c_str());
    qrTarget = nullptr;

    constexpr int x = 256;
    panel.text(x, 36, "Wi-Fiの設定");
    if (!details.unreachable.isEmpty())
        panel.text(x, 60, "接続できません: " + details.unreachable);

    panel.text(x, 92, "1. スマートフォンで左のQRコードを読み取る");
    panel.text(x + 24, 116, "Wi-Fi: " + details.accessPoint);
    panel.text(x + 24, 138, "パスワード: " + details.password);
    panel.text(x, 168, "2. 設定画面を開く  " + details.address);
    panel.text(x, 198, "3. 自宅のWi-Fiと市区町村を保存する");
    panel.text(x, 240,
        "Bluetooth: " + details.bleName + "  番号: " + details.blePasskey);
}
