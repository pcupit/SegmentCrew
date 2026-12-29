# SegmentCrew · v0.6.2-beta

A crew of tiny workers climbs ladders, passes glowing bars between them and rebuilds the clock every minute. Runs on the 4 MB ESP32-2432S028 / HW-458 dual-USB Cheap Yellow Display with an ILI9341-compatible panel.

**[Install SegmentCrew from your browser →](https://pcupit.github.io/SegmentCrew/)**

Use desktop Chrome or Edge and a USB data cable. The installer is for the 4 MB dual-USB ILI9341 board above. It replaces the current firmware. [Back up first](#usb-and-first-flash) if you want to keep it. Select only the CYD and leave **Erase device** unchecked. After installation, close the dialog and [configure Wi-Fi over USB](https://pcupit.github.io/SegmentCrew/wifi.html) or use [phone setup](#add-wi-fi-from-a-phone). The public build contains no network credentials.

**New in v0.6.2-beta** · [Configure up to eight networks over USB](#configure-wi-fi-over-usb) without rebuilding. The clock includes [automatic time zone detection](#automatic-time-zone-detection) and a ten-second startup screen showing the firmware version, Wi-Fi connection, time sync and time zone source.

**20:59 → 21:00** · A 24-second software rendering using the clock’s C++ animation code.

https://github.com/user-attachments/assets/ad25279e-2de2-401a-99f7-69cb9bb45ae7

## Building from source

1. On Linux, run `chmod +x deploy.sh tools/test-deploy.sh` once after cloning. Follow [Linux build](#linux-build) and [USB and first flash](#usb-and-first-flash). Back up the board before replacing its firmware.
2. Use [phone setup](#add-wi-fi-from-a-phone) or the optional private JSON file. A 2.4 GHz network with NTP access is required for initial time sync.
3. For later uploads, pair the board with deploy.sh as described below.

Beta limitations include panel variations, occasional worker overlap and experimental BLE provisioning. The original code is [MIT licensed](LICENSE). See [third-party notices](THIRD_PARTY.md).

## Configure Wi-Fi over USB

1. [Install v0.6.2-beta](https://pcupit.github.io/SegmentCrew/) once if you have an older version. Leave **Erase device** unchecked. Close the install dialog and any serial monitor. Leave the clock running normally on USB.
2. Open [Configure Wi-Fi](https://pcupit.github.io/SegmentCrew/wifi.html) in desktop Chrome or Edge. Add up to eight visible 2.4 GHz networks in priority order or import a private file matching [wifi.example.json](wifi.example.json). Select **Open network** only for networks without passwords.
3. Click **Save to clock** and choose the same CYD serial port. The page waits for a SegmentCrew response before sending the list. On success the clock restarts. Check for a green Wi-Fi icon and the correct time. You can return to this page later without reinstalling.

By default the new entries come first, matching names are updated and other saved networks follow. If the combined list exceeds eight, nothing is saved. To remove old entries, enter the complete list and select **Replace**. USB and Bluetooth share these eight slots. Compiled defaults on custom builds stay separate. Networks can be entered while away from them, so a successful save confirms storage only.

The setup page processes the file locally and sends credentials over the selected USB cable. It does not upload them to GitHub, save them in browser storage or read passwords from the clock. USB data and the board’s flash are unencrypted. Use a trusted computer and board. Anyone with serial access can replace the saved list. Keep local files and flash backups private.

## Add Wi-Fi from a phone

Install the Bluetooth-capable crew firmware once per CYD by USB. After that, adding or changing a network needs only the clock and a phone.

1. Install Espressif’s **ESP BLE Provisioning** app for [Android](https://play.google.com/store/apps/details?id=com.espressif.provble) or [iPhone](https://apps.apple.com/au/app/esp-ble-provisioning/id1473590141). Enable Bluetooth and allow camera and nearby-device access when prompted.
2. With the clock powered and running, hold **BOOT** for two seconds and release when prompted. Avoid holding BOOT during power-up or RESET. The clock restarts into a dedicated three-minute setup session.
3. Scan the screen QR inside the app. It contains a fresh session secret. Keep it private. The device advertises as PROV_ followed by six hexadecimal characters.
4. Choose an available 2.4 GHz network and enter its password in the app. Wait for **Wi-Fi saved** and automatic restart. A successful Wi-Fi connection is required to save the profile. The clock then gets time from NTP as usual.
5. Repeat for another network or another clock. Press BOOT briefly on the QR screen to cancel. On failure or timeout the clock returns to normal operation. To retry, start again with a fresh QR code.

Normal clock mode does not advertise Bluetooth. Setup uses Espressif Security 1 with a random proof of possession. Up to eight USB and phone profiles are stored in local ESP32 NVS. Phone setup moves the verified entry to the front. Adding a ninth by phone replaces the last saved profile. Reusing an SSID updates its password. Phone entries take priority over matching JSON entries. The clocks do not share profiles. A normal USB update preserves NVS. Treat the device and flash dumps as private because this project does not enable flash encryption.

The Bluetooth build uses crew_partitions.csv to combine the two original app slots for a larger USB-installed application. NVS and filesystem offsets are unchanged. No OTA update slot is available. Use the full upload command in deploy.sh when moving between firmware layouts.

## One-command deployment on Linux

Connect your paired CYD with a USB data cable and close any serial monitor. Run as your regular Linux user.

```sh
cd SegmentCrew
./deploy.sh
```

The script uses the existing .venv and .pio-core, builds the default firmware in platformio.ini and uploads it to the verified USB port. Uploading replaces the running firmware. Leave the cable connected until the script reports completion. If the port needs access, enter your Linux sudo password at the terminal prompt. Only setfacl runs with elevated privileges. Access expires on unplug. No manual activation or port number is needed.

- `./deploy.sh --check` checks access and reads the paired ESP32 identity. This resets the board without flashing.
- `./deploy.sh --build-only` builds without a board.
- `tools/test-deploy.sh` exercises simulated devices and failure paths.

The script accepts one matching 1A86:7523 adapter and checks the ESP32 MAC against private/cyd.mac before upload. If several adapters match, disconnect the others. A missing or changed device stops deployment. Both authorized CYDs are paired on Linux, one MAC per line. On a fresh installation, complete the Linux setup and first-flash identification below, then save each verified MAC as one colon-separated line in private/cyd.mac. Never pair solely by USB adapter type.

## Live crew display

The top row shows white 24-hour local time and date (`hh:mm:ss` and `dd/mm/yyyy` by default), including during animations. Large digits use white segments with a green outline and a matching blinking colon. The 28 pieces use the [reference layout](docs/display-reference.svg). One Arduino task owns the display and reuses a single strip buffer for the header and crew. No full frame buffer, SD card or touch setup is needed.

Workers enter in staggered groups from second 50, or as early as second 47 for six or more workers. The scheduler compares arrival times from both sides, prioritizes early pickups and penalizes close crossings. Random preferences keep the paths varied. Each changed segment position has a worker. The scheduler pairs nearby removals and additions across all four digits. Nearby pairs use adjacent ladders, climb to a shared rung height and pass the bar horizontally three seconds before the minute. Longer transfers and pairs without ladder clearance meet on the floor. Unpaired additions arrive with stock. Surplus removals come down after the minute changes. The target mask takes effect at second 00. At second 02 workers start leaving through the nearest edge, closest first. They walk at the same speed, 600 ms apart on each side. When both sides are in use the right queue starts 300 ms later. The animation ends when the last worker clears the screen.

The clock computes the next local face from the next UTC minute, so daylight-saving transitions follow the configured zone. A clock correction outside the active window discards the old plan. Rendering reuses a 320×32 strip (20,480 bytes of pixel data), with static time updates if allocation fails. The entrance planner reduces crowding in three lanes. Workers can still briefly overlap at ladders and during transfers.

Use `pio run -t upload --upload-port "$PORT"` after completing USB identification and backup below. Watch at least one change, checking both the small readout and the final large digits. For a transfer, watch a minute ending in 2 change to 3. For a removal only, watch 8 change to 9. The serial log reports workers, reuse, incoming, surplus and ladder pass counts, then rendered frames and elapsed milliseconds.

## Linux build

From the project root with Python 3, venv support and g++ installed, create the environment once. 

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install platformio==6.2.0
export PLATFORMIO_CORE_DIR="$PWD/.pio-core"
pio run
pio test -e native
pio run -e cyd_ili9341
pio run -e diagnostic_ili
pio run -e cyd2usb_st7789
```

Repeat activation and export in new shells. On Debian without ensurepip, install the distribution's python3-venv package or create the venv with --without-pip and run the PyPA get-pip.py bootstrap using .venv/bin/python. PlatformIO downloads the pinned dependencies on first use. For a clean rebuild run `pio run -t clean && pio run`. For a cold, offline-credentials build, copy only platformio.ini, crew_partitions.csv, src/, test/, include/*.hpp, include/Panel.h and tools/wifi_config.py into a fresh directory preserving paths. Repeat setup there with a fresh core directory and internet access.

## Milestone 5 Wi-Fi list

Edit **wifi.local.json** in the project root. For a fresh checkout only, copy wifi.example.json to wifi.local.json and restrict it to your user. Use a JSON array, for example

```json
[
  {"ssid": "Example Home", "password": "replace-me-at-home"},
  {"ssid": "Example Hotspot", "password": "replace-me-away"}
]
```

Save the list and run `./deploy.sh` with one paired clock plugged in. Editing the JSON defaults requires a new upload. For changes without uploading use phone setup above. Both `pio run` and the deployment script use tools/wifi_config.py to generate a private header inside .pio. An absent file or an empty array selects offline mode if no phone profiles are saved. Invalid entries stop the build without printing their contents. Keep the JSON, generated headers, binaries and backups private. Each configured image embeds all credentials.

Use visible 2.4 GHz networks with internet access. With a single entry the clock connects directly. With multiple entries it scans asynchronously and tries visible matches in priority order, phone profiles first and then the JSON list. Each attempt has a 15-second timeout. After exhausting the list or losing a connection, it waits 30 seconds before searching again. The clock stays on a working association, even if a higher-priority network appears. There is no captive portal login. An empty password denotes an open network.

The upper-right Wi-Fi symbol pulses amber while scanning or joining, turns green after DHCP, flashes white for 1.2 seconds after a successful time update, and turns slate gray when offline or waiting to retry. Green indicates a local connection. The time and date remain dashed until the first successful NTP reply.

## Automatic time zone detection

**Connect the clock to Wi-Fi and leave `timezone` out of your configuration for automatic detection.** The crew clock shows which source it used during startup. It checks these options in order.

| Startup message | How the clock chooses local time |
| --- | --- |
| Time zone from JSON | A `timezone` rule in `clock.local.json` takes priority. The clock skips the location request. |
| Time zone from Wi-Fi | After NTP sets the clock, the ESP32 asks [ipwho.is](https://ipwhois.io/documentation) over HTTPS for the time zone associated with its public IP address. |
| Time zone fallback | If the lookup fails or returns an unknown zone, the clock uses Australia/Sydney, including daylight saving. |

NTP supplies the time. The zone determines the local hour and date. The clock needs an initial NTP reply after each power-up, even with a manual zone. If the screen says **Checking Wi-Fi zone**, Sydney is provisional. The clock switches to the normal display after ten seconds and finishes the lookup in the background.

The clock retries failed lookups after ten minutes and checks again when it reconnects. It does not save the detected zone across restarts. Once synchronized, it keeps ticking through Wi-Fi outages. Regular ten-minute NTP updates are independent of the zone lookup.

**Privacy and accuracy.** The lookup service sees your public IP. The request contains no Wi-Fi name, password or board identifier. VPNs, mobile providers and ISP routing can place you in the wrong zone. Set a manual zone below to correct it or disable the lookup.

The firmware uses [local transition data](include/ZoneData.hpp) for 598 IANA zone names, including daylight-saving changes. The table covers 2024 through the signed 32-bit time limit in January 2038. To refresh it after rule changes, run `python3 tools/generate-zones.py` on Linux with Python 3.9+ and current system tzdata, then rebuild. Normal builds use the included table.

## Time zone, NTP and date format

Create `clock.local.json` beside `platformio.ini` and rebuild and upload after editing. Git ignores this file. All three settings are optional. For example, this keeps automatic detection and changes only the date format.

```json
{ "dateformat": "iso" }
```

To lock the clock to Stockholm time, copy [clock.example.json](clock.example.json) to `clock.local.json`. Remove the `timezone` entry to restore automatic detection.

```json
{
  "timezone": "CET-1CEST,M3.5.0,M10.5.0/3",
  "ntp": "se.pool.ntp.org",
  "dateformat": "iso"
}
```

Common `timezone` examples:

| Region | Example locality | `timezone` value |
| --- | --- | --- |
| Europe | Stockholm | `CET-1CEST,M3.5.0,M10.5.0/3` |
| North America | New York | `EST5EDT,M3.2.0,M11.1.0` |
| South America | São Paulo | `BRT3` |
| Africa | Johannesburg | `SAST-2` |
| Asia | Tokyo | `JST-9` |
| Oceania | Sydney | `AEST-10AEDT,M10.1.0/2,M4.1.0/3` |

These examples use current time-zone rules; daylight-saving rules may need updating if local laws change.

- `timezone` accepts a [POSIX TZ rule](https://www.gnu.org/software/libc/manual/html_node/TZ-Variable.html). Use a fixed offset such as `UTC0` or supply both daylight-saving transitions in month.week.weekday form as shown above. The build checks syntax. Use the POSIX rule from the table, not an IANA name like `Europe/Stockholm`.
- `ntp` sets the first time server by hostname or IPv4 address. The default is `au.pool.ntp.org`, with `pool.ntp.org` and `time.google.com` as backups.
- `dateformat` accepts `dmy` (dd/mm/yyyy, default), `mdy` (mm/dd/yyyy) or `iso` (yyyy-mm-dd).
- `workerstyle` accepts `crew` (default, yellow helmets and orange vests) or `lemmings` (solid green hair, blue dungarees and bare skin, an homage to the classic game). Only the sprite changes; the animation and choreography are identical.

For host tests run `python3 tools/test-wifi.py`, `tools/test-deploy.sh` and `pio test -e native`. To check the periodic sync, monitor at 115200 baud and look for a second time synchronization message about ten minutes after the first.

## USB and first flash

Use one data cable, USB-A to USB-C first, Micro-USB as fallback. Compare `pio device list` and `ls -l /dev/serial/by-id/` before and after plugging in. Confirm the physical CYD and set PORT below to the observed path. Close other serial monitors. Check `id` and `ls -l "$PORT"` for access. With permission a temporary grant is `sudo setfacl -m "u:$USER:rw" "$PORT"` until unplug.

**Uploading replaces the factory firmware.** Save a private backup first. The commands below assume a confirmed 4 MB chip. Stop on any error, unexpected chip or size. Never overwrite an existing backup.

```sh
PORT=/dev/ttyUSB0
ESP=.pio-core/packages/tool-esptoolpy/esptool.py
python "$ESP" --port "$PORT" flash_id
umask 077
mkdir -p private
test ! -e private/factory.bin &&
  python "$ESP" --port "$PORT" --baud 460800 read_flash 0 0x400000 private/factory.bin &&
  python "$ESP" --port "$PORT" --baud 460800 verify_flash 0 private/factory.bin
```

Keep a verified 4194304-byte copy safe. To restore only on the original board, after confirming identity, use `python "$ESP" --port "$PORT" write_flash 0 private/factory.bin`. No full erase is needed.

```sh
pio run -e diagnostic_ili -t upload --upload-port "$PORT"
pio device monitor --port "$PORT" --baud 115200
```

Tap RESET for boot output. Exit monitor with Ctrl+C. If sync fails, hold BOOT, tap RESET, release BOOT when connecting. Check red, green, blue, white and black bars left to right, red/green top corners, blue/white bottom corners, continuous border and upright 320×240 clock. Diagnostic skips association. For a blank or incorrect panel check backlight, then test one change at a time in include/Panel.h (rotation 1 or 3, RGB/BGR, inversion). Panel variants differ. The cyd_ili9341 profile passed the visual test. Uploads use 460800 baud. Reduce upload_speed to 115200 for a marginal cable.

```sh
pio run -e crew_ili9341 -t upload --upload-port "$PORT"
pio device monitor --port "$PORT" --baud 115200
```

For the live build, confirm a DHCP address and the NTP confirmation on serial. Compare the displayed hour and minute with the expected local time. Check blinking and at least one minute change.

