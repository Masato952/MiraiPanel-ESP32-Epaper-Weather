# MiraiPanel roadmap

This is a proposed roadmap, not a delivery commitment.

## First public preview

- [x] English and Japanese project introduction
- [x] USB setup and local configuration instructions
- [x] Optional local web and OTA authentication in source
- [x] Build the firmware and LittleFS image locally with the bundled board definition
- [ ] Repeat from a clean release checkout and verify USB flashing on the target CrowPanel
- [ ] Verify weather fetch, display refresh, web settings and OTA with the new config
- [ ] Review screenshot privacy, icon attribution and project license
- [ ] Publish a Japanese introduction on Qiita after hardware verification

## Next release: usability

- [x] Improve first-run setup and Wi-Fi recovery.
- [x] Add clearer weather-data error/stale indicators.
- [x] Improve configuration validation and responsive web layout.
- Reduce ghosting after partial refreshes.
- Flash the firmware from a browser.
- Record real power consumption and investigate deep sleep trade-offs.

## Later: home dashboard

- Optional temperature/humidity sensor.
- Calendar and household reminders.
- MQTT / Home Assistant integration.
- Additional display layouts and configurable modules.

Prioritize based on issue reports, hardware constraints and actual user feedback.
