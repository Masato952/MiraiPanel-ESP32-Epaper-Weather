#include "DisplayManager.h"

template<typename GxEPD2_Type, const uint16_t page_height>
class MyGxEPD2 : public GxEPD2_BW<GxEPD2_Type, page_height>
{
public:
    using Base = GxEPD2_BW<GxEPD2_Type, page_height>;

    uint8_t* shadowBuffer = nullptr;
    int width, height;

    MyGxEPD2(GxEPD2_Type epd2)
        : Base(epd2)
    {
        width = GxEPD2_Type::WIDTH;
        height = GxEPD2_Type::HEIGHT;
    }

    void setShadowBuffer(uint8_t* buf) {
        shadowBuffer = buf;
    }

    void drawPixel(int16_t x, int16_t y, uint16_t color) override
    {
        // 👉 先走原来的
        Base::drawPixel(x, y, color);

#if ENABLE_DEBUG_SERVER
        if (!shadowBuffer) return;

        if (x < 0 || x >= width || y < 0 || y >= height)
            return;

        int index = x + y * width;
        int byteIndex = index / 8;
        int bitIndex = 7 - (index % 8);

        if (color == GxEPD_BLACK)
            shadowBuffer[byteIndex] &= ~(1 << bitIndex);
        else
            shadowBuffer[byteIndex] |= (1 << bitIndex);
#endif
    }
};