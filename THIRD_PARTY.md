# Third-party components

The MIT license covers original SegmentCrew material. The [browser installer](https://pcupit.github.io/SegmentCrew/) distributes compiled firmware for Espressif hardware. See the [binary notices and licence texts](docs/NOTICES.txt) and [corresponding source](https://github.com/pcupit/SegmentCrew/tree/79b9444c0cd48038737fbd13e0b7fa7cc1ef79b7). PlatformIO fetches the dependencies specified in platformio.ini. They retain their own licenses.

- [Arduino-ESP32 2.0.17](https://github.com/espressif/arduino-esp32/tree/2.0.17) includes WiFi and Preferences. The core uses LGPL-2.1 and incorporates separately licensed ESP-IDF components and vendor libraries.
- [TFT_eSPI 2.5.43](https://github.com/Bodmer/TFT_eSPI/blob/master/license.txt) includes BSD, MIT and component-specific notices, including Adafruit contributions.
- [M5GFX 0.3.1](https://github.com/m5stack/M5GFX/tree/0.3.1) is MIT licensed and is used only by the CoreS3 SE build.
- [Unity 2.6.1](https://github.com/ThrowTheSwitch/Unity/tree/v2.6.1) is an MIT-licensed native test dependency.
- [PlatformIO](https://github.com/platformio/platformio-core) and [Espressif32](https://github.com/platformio/platform-espressif32) are external build tools.

Before distributing compiled firmware, review the exact linked components for notice, source availability and relinking obligations. Never distribute a configured image or flash dump.

- The generated UTC offset schedules in include/ZoneData.hpp use the public-domain [IANA time zone database](https://www.iana.org/time-zones). The generator records the data version in the file.
