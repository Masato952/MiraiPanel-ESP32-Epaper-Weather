#include "WeatherRenderer.h"
#include "WeatherPngIcons.h"
#include "WeatherSvgIcons.h"


void WeatherRenderer::render(
    DisplayManager& displayManager,
    const WeatherData& data
)
{
    displayManager.fillScreen(GxEPD_WHITE);

    displayManager.setTextColor(GxEPD_BLACK);

    // ====================================
    // Layout
    // ====================================
    const int cardW = 240;
    const int cardH = 200;

    const int gap = 16;

    const int startX = 20;

    const int startY = 30;

    // ====================================
    // Cards
    // ====================================

    renderForecastCard(
        displayManager,
        startX,
        startY,
        cardW,
        cardH,
        data.today
    );

    renderForecastCard(
        displayManager,
        startX + cardW + gap,
        startY,
        cardW,
        cardH,
        data.tomorrow
    );

    renderForecastCard(
        displayManager,
        startX + (cardW + gap) * 2,
        startY,
        cardW,
        cardH,
        data.dayAfterTomorrow
    );
    // ====================================
    // Footer
    // ====================================

    displayManager.setFont(nullptr);

    displayManager.setTextSize(1);

    displayManager.drawUTF8(
        20,
        255,
        data.cityName.c_str()
    );

    displayManager.drawUTF8(
        300,
        255,
        data.publishingOffice.c_str()
    );

    displayManager.drawUTF8(
        620,
        255,
        data.wifiText.c_str()
    );
}

void WeatherRenderer::renderForecastCard(
    DisplayManager& displayManager,
    int x,
    int y,
    int w,
    int h,
    const ForecastItem& item
)
{
    // ====================================
    // Card Border
    // ====================================

    displayManager.drawRect(
        x,
        y,
        w,
        h,
        GxEPD_BLACK
    );

    // ====================================
    // Day Label
    // ====================================

    displayManager.setFont(nullptr);

    displayManager.setTextSize(2);

    displayManager.drawUTF8(
        x + 16,
        y + 28,
        item.dayLabel.c_str()
    );

    // ====================================
    // Temperature
    // ====================================

    // JMA omits temperatures that are no longer forecast.
    char maxBuf[12] = "--";
    char minBuf[12] = "--";

    if (!isnan(item.tempMax))
        snprintf(maxBuf, sizeof(maxBuf), "%.0f", item.tempMax);

    if (!isnan(item.tempMin))
        snprintf(minBuf, sizeof(minBuf), "%.0f", item.tempMin);

    char tempBuf[32];

    snprintf(
        tempBuf,
        sizeof(tempBuf),
        "%s / %s",
        maxBuf,
        minBuf
    );

    displayManager.setTextSize(2);

    displayManager.drawUTF8(
        x + 150,
        y + 28,
        tempBuf
    );

    drawIcon(
        displayManager,
        x + 210,
        y + 14,
        Celsius_xs
    ); 

    // ====================================
    // Weather Icon
    // ====================================

    const unsigned char* bmp =
        getWeatherIcon(
            item.weatherCode,
            "md"
        );

    if (bmp)
    {
        // 130x72 icon
        // centered

        int iconX =
            x + (w - 130) / 2;

        int iconY =
            y + 38;

        drawIcon(
            displayManager,
            iconX,
            iconY,
            bmp
        );
    }
    // ====================================
    // Weather Text
    // ====================================

    const char* weatherText =
        getWeatherText(
            item.weatherCode
        );

    displayManager.setTextSize(2);

    // center align
    int textX =
        x + 16;

    displayManager.drawUTF8(
        textX,
        y + 125,
        weatherText
    );


    // ====================================
    // Rain Probability
    // ====================================

    displayManager.setTextSize(2);

    const char* labels[4] =
    {
        "00-06",
        "06-12",
        "12-18",
        "18-24"
    };

    const int startX =
        x + 10;

    const int startY =
        y + 160;

    const int colWidth =
        56;

    drawIcon(
        displayManager,
        startX,
        startY + 8,
        rainpercent_xs
    );

    for (int i = 0; i < 4; i++)
    {
        int colX =
            startX + i * colWidth;

        // time label
        displayManager.drawUTF8(
            colX + 10,
            startY,
            labels[i]
        );

        // probability

        char popText[16];

        if (item.rainProbability[i] == 255)
        {
            snprintf(
                popText,
                sizeof(popText),
                "--%%"
            );
        }
        else
        {
            snprintf(
                popText,
                sizeof(popText),
                "%d%%",
                item.rainProbability[i]
            );
        }

        displayManager.drawUTF8(
            colX + 24,
            startY + 28,
            popText
        );
    }

    // ====================================
    // Wind
    // ====================================

    // if (item.windText.length() > 0)
    // {
    //     displayManager.drawUTF8(
    //         x + 18,
    //         y + 192,
    //         item.windText.c_str()
    //     );
    // }
}

uint16_t WeatherRenderer::drawIcon(
    DisplayManager& displayManager,
    int x,
    int y,
    const unsigned char* bmp
)
{
    if (!bmp)
        return 0;

    uint16_t width =
        bmp[0] | (bmp[1] << 8);

    uint16_t height =
        bmp[2] | (bmp[3] << 8);

    const unsigned char* imageData =
        bmp + 4;

    displayManager.drawBitmap(
        x,
        y,
        imageData,
        width,
        height,
        GxEPD_BLACK
    );

    return width;
}

const char* WeatherRenderer::getWeatherText(
    int weatherCode
)
{
    for (
        const auto& item :
        weatherTextTable
    )
    {
        if (
            item.code ==
            weatherCode
        )
        {
            return item.text;
        }
    }

    return "---";
}

const unsigned char* WeatherRenderer::getWeatherIcon(
    int weatherCode,
    const String&
)
{
    if (
        weatherCode < 0 ||
        weatherCode >= (
            sizeof(iconTable) /
            sizeof(iconTable[0])
        )
    )
    {
        return nullptr;
    }

    return iconTable[weatherCode];
}


