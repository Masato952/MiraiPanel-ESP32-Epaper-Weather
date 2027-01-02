# Release verification

## v1.1.0-preview.1

Tested on 2027-01-02 on the same CrowPanel with an Android phone.

- [x] Without `config.json`, join the access point from the QR code; the settings page opens by itself. Save, restart, connect and show the forecast.
- [x] BLE refuses a write before pairing and accepts it after the six-digit number.
- [x] Leave setup and show the forecast once the saved network answers (simulated in a test build).
- [x] Show the issue time. With a simulated clock, show and clear the outdated notice, and move the columns on at midnight, online and offline.
- [x] Repeat the web password and settings checks.
- [x] Show the web address on the screen. `miraipanel.local` also works, but lookups from a Windows PC failed at times although the device answered.
- [x] Reject a wrong OTA password; update with the right one.
- [x] Build the firmware and filesystem from a copy that contains only the repository files. Firmware: 2,041,477 bytes of program flash, 81,924 bytes of static RAM.
- [ ] Set up from an iPhone.
- [ ] Send Wi-Fi settings over BLE; stop BLE after five wrong numbers.
- [ ] Compare all three columns with the JMA data from the 17:00 report.
- [ ] Restart a real router while the device is running.
- [ ] Run for 24 hours.

## v1.0.0-preview.4

The code and web pages taken from AeroDashboard were replaced. Tested again on 2027-01-02 on the same CrowPanel.

- [x] Compare all three columns with the JMA data from the 05:00 report; see consecutive dates with the 11:00 report.
- [ ] Compare all three columns with the JMA data from the 17:00 report.
- [x] Match the preview.3 screen pixel for pixel, apart from the signal strength.
- [x] See one full refresh, two partial refreshes, then a full refresh with `full_refresh_every_n` set to 3.
- [x] Recover after a failed connection at boot and after a dropped connection (simulated in a test build).
- [x] Repeat the web password, settings and city name checks.
- [x] Reject a wrong OTA password; update with the right one.
- [x] Trace the origin and license of bundled artwork and code; add LICENSE and THIRD_PARTY_NOTICES.md.
- [ ] Restart a real router while the device is running.
- [ ] Run for 24 hours.

Firmware: 1,441,117 bytes of program flash, 60,444 bytes of static RAM.

## v1.0.0-preview.3

Tested on 2027-01-02 on a CrowPanel 5.79-inch (ESP32-S3, 8 MB flash, 8 MB PSRAM) over USB and Wi-Fi. The refresh cycle and the reboot check ran on preview.2; that code is unchanged.

- [x] Flash the firmware and filesystem over USB.
- [x] Compare all three columns with the JMA data from the 05:00 report.
- [ ] Compare all three columns with the JMA data from the 17:00 report.
- [x] With `full_refresh_every_n` set to 3, see one full refresh, two partial refreshes, then a full refresh. Partial refreshes leave faint ghosting until the next full refresh.
- [x] Recover after a failed connection at boot and after a dropped connection. Both were simulated in a test build; a real router restart is still to be tested.
- [x] Reject unknown city names in the web settings and keep the previous settings.
- [x] Reject missing and wrong web passwords on every page. No response contained a Wi-Fi or management password.
- [x] Keep the Wi-Fi password after saving an empty field and rebooting.
- [x] Reject a wrong OTA password; update with the right one and boot from the new partition.
- [ ] Run for 24 hours.

Firmware: 1,454,009 bytes of program flash, 86,180 bytes of static RAM.

## v1.0.0-preview.2

- [x] Match forecasts to calendar dates. Earlier versions, including preview.1, could show the day after tomorrow in the second column and tomorrow's temperatures under today.
- [x] Run `test/forecast_parser_test.cpp` on a PC. It covers a saved 17:00 JMA report, a synthetic 05:00 report across a month end, and an empty document.
- [x] Build the firmware and the filesystem image.

The lists below are the original plan. See preview.3 above for device results. The measurements below are from preview.1.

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

The generated partition table uses the Arduino framework’s `default_8MB.csv`. LittleFS starts at `0x670000` and spans `0x180000` bytes.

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
