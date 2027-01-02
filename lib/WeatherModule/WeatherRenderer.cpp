#include "WeatherRenderer.h"
#include "ReportTime.h"
#include "WeatherPngIcons.h"
#include "WeatherSvgIcons.h"

// "2027-01-02T11:00:00+09:00" becomes "1月2日 11:00発表"
static String issueLabel(const String& reportDatetime)
{
    ReportTime::Fields time;
    if (!ReportTime::parse(reportDatetime.c_str(), time)) return "";

    char label[40];
    snprintf(label, sizeof(label), "%d月%d日 %02d:%02d発表",
        time.month, time.day, time.hour, time.minute);
    return label;
}

void WeatherRenderer::render(
    Panel& panel,
    const WeatherData& data,
    const String& signal,
    const String& webAddress,
    bool outdated
)
{
    panel.erase();

    const String issued = issueLabel(data.reportDatetime);
    if (issued.isEmpty())
        panel.banner("天気予報を取得できていません");
    else if (outdated)
        panel.banner("古い予報です。新しい予報を取得できていません（" + issued + "）");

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
        panel,
        startX,
        startY,
        cardW,
        cardH,
        data.today
    );

    renderForecastCard(
        panel,
        startX + cardW + gap,
        startY,
        cardW,
        cardH,
        data.tomorrow
    );

    renderForecastCard(
        panel,
        startX + (cardW + gap) * 2,
        startY,
        cardW,
        cardH,
        data.dayAfterTomorrow
    );
    // ====================================
    // Footer
    // ====================================

    panel.text(
        20,
        255,
        data.cityName.c_str()
    );

    // Starts after the longest city name.
    panel.text(
        172,
        255,
        webAddress
    );

    panel.text(
        300,
        255,
        data.publishingOffice.c_str()
    );

    panel.text(
        450,
        255,
        issued
    );

    panel.text(
        620,
        255,
        signal
    );
}

void WeatherRenderer::renderForecastCard(
    Panel& panel,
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

    panel.frame(x, y, w, h);

    // ====================================
    // Day Label
    // ====================================

    panel.text(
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

    panel.text(
        x + 150,
        y + 28,
        tempBuf
    );

    drawIcon(
        panel,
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
            panel,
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

    // center align
    int textX =
        x + 16;

    panel.text(
        textX,
        y + 125,
        weatherText
    );


    // ====================================
    // Rain Probability
    // ====================================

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
        panel,
        startX,
        startY + 8,
        rainpercent_xs
    );

    for (int i = 0; i < 4; i++)
    {
        int colX =
            startX + i * colWidth;

        // time label
        panel.text(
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

        panel.text(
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
    //     panel.text(
    //         x + 18,
    //         y + 192,
    //         item.windText.c_str()
    //     );
    // }
}

uint16_t WeatherRenderer::drawIcon(
    Panel& panel,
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

    panel.bitmap(x, y, width, height, imageData);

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


