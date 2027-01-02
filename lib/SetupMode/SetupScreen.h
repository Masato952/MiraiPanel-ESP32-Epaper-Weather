#pragma once

#include "Panel.h"

// Instructions shown while the device waits for its Wi-Fi settings.
namespace SetupScreen
{
struct Details
{
    String unreachable; // saved network that did not answer, if any
    String accessPoint;
    String password;
    String address;
    String bleName;
    String blePasskey;
};

void draw(Panel& panel, const Details& details);
}
