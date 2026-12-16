# FelisBattery

FelisBattery is a small native Sailfish OS battery monitor and read-only charging diagnostic utility designed for **Jolla Phone 2026**.

It only reads battery and charging information from the system and does not modify settings or write to sysfs.

## 1.0.1 (maintenance candidate)

- Missing measurements are displayed as unavailable rather than zero.
- Refresh every 2 seconds in the foreground, 10 seconds when inactive, and stop when suspended.
- Technical snapshots are generated on demand; use Refresh to update them. Copied diagnostics omit identifying and unrecognized fields; the local technical page still shows raw driver data.
- Report and About use the RPM version; the package includes its license and explicit native executable hardening.

## 1.0.0

- Updated About page to the Felis application family style, with version, author, license and project links.
- Battery monitoring and charging diagnostics are unchanged.

## 0.1.3

- `Full capacity` renamed to `Reported full capacity`
- `Design capacity` renamed to `Reported design capacity`
- kernel-reported capacity values are highlighted in red when they differ from Jolla's published **5450 mAh** specification for Jolla Phone 2026
- a short note on the main page explains the meaning of highlighted values
- FelisBattery does not replace or correct kernel values; it continues to display exactly what the system reports

## 0.1.2

- English is the default UI language
- Czech translation included (`cs_CZ`)
- all user-facing QML text is prepared for translation
- left-aligned page/section headings for a more natural left-to-right diagnostic layout
- main menu moved to the top as a Sailfish `PullDownMenu`
- all battery and charging values remain on one compact main page
- raw technical information stays on a separate page with standard Sailfish back/edge-swipe navigation
- `USB type` renamed to `Power source type`; FelisBattery does not guess the physical connector
- UI health/status values are localized; copied diagnostic reports deliberately stay English/raw
- cat + battery application icon retained

## Displayed battery data

- percentage and state
- instantaneous and average current
- voltage and calculated power
- temperature
- current charge
- reported full and design capacity
- calculated condition
- cycle count
- health
- technology


## Published specification comparison

For Jolla Phone 2026, Jolla currently publishes a battery capacity of **5450 mAh**:

https://commerce.jolla.com/products/jolla-phone-october-2026

FelisBattery compares the kernel-reported `CHARGE_FULL` and `CHARGE_FULL_DESIGN` values with this published capacity. If a reported value differs, the value is shown in red and a note is displayed on the main page.

The application does **not** replace, scale or correct the kernel values. The highlighted value is still the value exported by the Linux power-supply interface. Other dynamic battery and charging values are shown as reported or calculated from reported runtime data; they are not marked merely because Jolla does not publish a fixed reference value for them.

## Charging diagnostics

- power source connected
- charging mode
- power-source classification reported by the charging driver (e.g. SDP/DCP/CDP)
- active charging path
- input voltage
- input current and input power when the active driver exposes meaningful values

## Hardware support

Detailed charging diagnostics are designed and tested for **Jolla Phone 2026** and its MediaTek charging stack:

- `battery`
- `primary_chg`
- `primary_dvchg`
- `mtk-master-charger`

Other devices are **unsupported, but you can try them**. Generic battery values may still work if the device exposes the standard Linux power-supply interface.

The application is read-only. It does not modify charging controls.

## Sailjail

The 1.0.1 maintenance candidate enables Sailjail without extra permissions. Access to the four JP2026 power-supply interfaces and clipboard/links must be verified on a real device before release. No global sandbox policy changes are required or proposed.

## Translations

The source/default language is English. Czech is provided in:

`translations/harbour-felisbattery-cs.ts`

The project uses SailfishApp i18n support (`CONFIG += sailfishapp_i18n`). Additional languages can be added by adding another `.ts` file to `TRANSLATIONS`.

## Install via Harpoon

Open [Harpoon](https://github.com/JuhaniLehtimaeki/Harpoon), choose **Scan QR code** and scan the code below to add the application and receive future updates from GitHub Releases. Alternatively, add the [repository URL](https://github.com/MiPal666/FelisBattery) manually.

<img src="docs/harpoon-qr.svg" alt="Harpoon QR code for FelisBattery" width="222">

## Build

```sh
sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build
```
## Regression tests

On a host with Qt 5 development tools and Qt Test installed, run the tests out of tree:

```sh
mkdir -p /tmp/felisbattery-tests && cd /tmp/felisbattery-tests
qmake /path/to/FelisBattery/tests/batterymonitor-test.pro && make -j2 && ./tst_batterymonitor
```

Tests use a temporary simulated power-supply directory, never the live sysfs. Device tests are documented in [the maintenance checklist](docs/maintenance-1.0.1.md).

## License

Copyright © 2026 Michal Kasík

FelisBattery is licensed under the GNU General Public License v3.0 or later (GPL-3.0-or-later).

You are free to use, modify and redistribute the software. If you distribute a modified or derivative version, its corresponding source code must also be made available under the GPL.
