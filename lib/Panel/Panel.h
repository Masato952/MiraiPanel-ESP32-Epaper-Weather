#pragma once

#include "Board.h"

#include <Adafruit_GFX.h>
#include <U8g2_for_Adafruit_GFX.h>

// The screen is drawn on a one-bit canvas in RAM and sent to the e-paper
// controller in one go by show(). The web console reads the same canvas.
class Panel
{
public:
    static constexpr size_t RowBytes = Board::ScreenWidth / 8;

    void begin();

    void erase();
    void frame(int x, int y, int w, int h);
    void block(int x, int y, int w, int h); // filled
    void bitmap(int x, int y, int w, int h, const uint8_t* bits);
    void text(int x, int baseline, const String& utf8);
    void banner(const String& utf8); // white on black, along the top edge

    // Full refreshes flash the screen and remove ghosting. Partial refreshes
    // are faster and leave faint traces.
    void show(bool fullRefresh);

    // One canvas row, left to right, most significant bit first; 1 is white.
    const uint8_t* row(int y) const { return _canvas.getBuffer() + y * RowBytes; }

private:
    static constexpr uint16_t Black = 0;
    static constexpr uint16_t White = 1;

    GFXcanvas1 _canvas{Board::ScreenWidth, Board::ScreenHeight};
    U8G2_FOR_ADAFRUIT_GFX _font;
};
