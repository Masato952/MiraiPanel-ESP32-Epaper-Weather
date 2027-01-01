# First release verification

## v1.0.0-preview.2

- [x] Match forecasts to calendar dates. Earlier versions, including preview.1, could show the day after tomorrow in the second column and tomorrow's temperatures under today.
- [x] Run `test/forecast_parser_test.cpp` on a PC. It covers a saved 17:00 JMA report, a synthetic 05:00 report across a month end, and an empty document.
- [x] Build the firmware and the filesystem image.
- [ ] Compare all three columns with the JMA website on the device, after both the 05:00 and 17:00 reports.

The hardware checks below still apply. The measurements below are from preview.1.

## v1.0.0-preview.1

This tag is a source preview for feedback. No firmware or filesystem binaries are distributed. The hardware checks below remain open.

## Local verification on 2027-01-01

The preview was built on Windows from the release worktree based on `18e416b`. The checks below ran without a connected board.

- [x] Build the firmware with `pio run` and the filesystem with `pio run -t buildfs`. PlatformIO Core 6.2.0 used a fresh Espressif32 6.12.0 platform package, the project’s N8R8 board definition and the library versions in [platformio.ini](../platformio.ini).
- [x] Inspect the LittleFS image. It contained the city map, eight web files and `config.json.example`. It contained no `config.json`.
- [x] Run `node --test test/settings.test.js` with Node.js 24.22.0. Both tests passed, including UTC preservation and password handling after failed and successful saves.
- [x] Run temporary C++ host simulations with mock storage, HTTP requests and display calls. They covered rejected updates, redacted configuration responses, password persistence, short writes, rename failures and refresh intervals of 1 and 3.

| Build measurement | Used | Available |
| --- | ---: | ---: |
| Static RAM | 86,124 bytes | 327,680 bytes |
| Program flash | 1,441,357 bytes | 3,342,336 bytes per OTA slot |
| Firmware binary | 1,441,728 bytes | 3,342,336 bytes per OTA slot |

The generated partition table uses the Arduino framework’s `default_8MB.csv`. LittleFS starts at `0x670000` and spans `0x180000` bytes. The CSV with the same name in the project root describes a different layout. Use the generated table when checking offsets.

## Build and hardware still to verify
- [ ] Repeat both builds from a clean checkout of the final release commit.
- [ ] Confirm CrowPanel revision, USB upload and LittleFS upload.
- [ ] Verify city selection and the three-day forecast. With `full_refresh_every_n` set to 3, check for one full refresh followed by two partial refreshes. With 1, check that every refresh is full.
- [ ] Test Wi-Fi loss, invalid city, malformed config and JMA timeout; document behavior.
- [ ] Run at least 24 hours; record refresh stability and measured power if available.

## Local access
- [ ] Missing/short web and OTA credentials leave those services disabled while the display still works.
- [ ] Valid web credentials allow screenshot, settings and logs; incorrect credentials reject access.
- [ ] No Wi-Fi or management passwords are returned in settings responses; old raw config route is removed.
- [ ] Saving an empty Wi-Fi password preserves the existing one; changing it and rebooting connects as expected.
- [ ] Settings save with the browser UI; rejected requests do not mutate settings.
- [ ] OTA requires configured credentials; test failure and success, keep USB recovery available.
- [x] Exclude the two old log screenshots containing network identifiers from the preview.
- [ ] Review any new photos and logs for identifying information before publishing them.

## License and distribution
- [ ] Confirm project license and copyright holder; add complete LICENSE.
- [ ] Verify source/license for PNG, PSD, SVG assets and generated headers; preserve attribution and required notices or replace incompatible assets.
- [ ] Verify JMA data-use conditions before distributing assets/data.
- [ ] Check Git history for accidentally committed credentials. Rotate any credentials reused from source.
- [ ] Do not publish a LittleFS image containing local configuration.
- [ ] Complete the hardware and licensing checks before a stable release or distributing binaries. Document remaining limitations.
- [ ] Draft Qiita introduction with actual project photos.
