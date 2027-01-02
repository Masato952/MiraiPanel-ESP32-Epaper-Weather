#include "Panel.h"

#include "AppLog.h"

#include <GxEPD2_BW.h>
#include <SPI.h>

static_assert(Board::ScreenWidth % 8 == 0, "canvas rows must be whole bytes");

// The driver is used directly: GxEPD2_BW would keep a second frame buffer.
static GxEPD2_579_GDEY0579T93 controller(
    Board::PanelSelect, Board::PanelCommand, Board::PanelReset, Board::PanelBusy);

void Panel::begin()
{
    pinMode(Board::PanelPower, OUTPUT);
    digitalWrite(Board::PanelPower, HIGH);
    delay(100); // let the panel supply settle

    SPI.begin(Board::PanelClock, -1, Board::PanelData, -1);
    controller.selectSPI(SPI, SPISettings(4000000, MSBFIRST, SPI_MODE0));
    controller.init(0, true, 2, false);

    _font.begin(_canvas);
    _font.setFont(u8g2_font_b16_b_t_japanese3);
    _font.setForegroundColor(Black);
    _font.setBackgroundColor(White);
    erase();
}

void Panel::erase()
{
    _canvas.fillScreen(White);
}

void Panel::frame(int x, int y, int w, int h)
{
    _canvas.drawRect(x, y, w, h, Black);
}

void Panel::block(int x, int y, int w, int h)
{
    _canvas.fillRect(x, y, w, h, Black);
}

void Panel::bitmap(int x, int y, int w, int h, const uint8_t* bits)
{
    _canvas.drawBitmap(x, y, bits, w, h, Black);
}

void Panel::text(int x, int baseline, const String& utf8)
{
    _font.drawUTF8(x, baseline, utf8.c_str());
}

void Panel::banner(const String& utf8)
{
    block(0, 0, Board::ScreenWidth, 24);
    _font.setForegroundColor(White);
    _font.setBackgroundColor(Black);
    text(20, 18, utf8);
    _font.setForegroundColor(Black);
    _font.setBackgroundColor(White);
}

void Panel::show(bool fullRefresh)
{
    const uint8_t* pixels = _canvas.getBuffer();
    if (!pixels)
    {
        AppLog::line("[Panel] No memory for the canvas");
        return;
    }

    constexpr int w = Board::ScreenWidth;
    constexpr int h = Board::ScreenHeight;
    const unsigned long started = millis();

    if (fullRefresh)
        controller.writeImageForFullRefresh(pixels, 0, 0, w, h);
    else
        controller.writeImage(pixels, 0, 0, w, h);
    controller.refresh(!fullRefresh);

    // The next partial refresh is computed against this image.
    controller.writeImageAgain(pixels, 0, 0, w, h);
    controller.hibernate();

    AppLog::line("[Panel] %s refresh, %lu ms",
        fullRefresh ? "Full" : "Partial", millis() - started);
}
