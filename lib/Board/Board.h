#pragma once

// Elecrow CrowPanel ESP32-S3 5.79-inch: wiring and panel size.
namespace Board
{
constexpr int PanelPower = 7; // high = panel powered
constexpr int PanelClock = 12;
constexpr int PanelData = 11;
constexpr int PanelSelect = 45;
constexpr int PanelCommand = 46;
constexpr int PanelReset = 47;
constexpr int PanelBusy = 48;

constexpr int ScreenWidth = 792;
constexpr int ScreenHeight = 272;
}
