# App guide

*[Esta guía en español](USO.md) (more detailed)*

Hold `QUICK` and touch an app to open it. Do it again to close it, or use `CLOSE APP` in its menu. The apps use the lower part of the
screen, so turn the spectrum scope off and close the radio's menus. The list has two pages: JS8 and WSPR are on the second. Files go to the `IC-7300` folder of the SD card.

## First time
The first app you open asks for the language. Your callsign is asked for when you want to transmit. If `MY CALL` is set on the radio it is
already filled in, so just press `OK`. Language, callsign and grid are shared by all the apps (`LINCE.SET`). Nothing is transmitted
without a callsign.

## The menu, the same in every app
`MENU` is at the bottom right. In FT8, touch the list first to open the full screen.

| Button | What it does |
|---|---|
| `BAND` | Sets the radio to the usual frequency and mode. **The frequency only changes when you touch a band** |
| `CALLSIGN`, `GRID` | Your details |
| `IDIOMA / LANGUAGE` | Spanish or English |
| `HELP` | The basics of that app on one screen |

Check that you may use a frequency, and that it is clear, before you transmit.

## Transmitting
- **Radio:** USB, `COMP` off, `TBW` wide, very little ALC. CW is different: radio in CW with `BK-IN` on.
- **Power:** JS8, RTTY, PSK, Olivia, SSTV and WSPR transmit without breaks. Stay at half power or less and watch the temperature.
- **`PREPARING SD`:** the app writes a silent voice file to the card first. It borrows a voice memory and leaves your recordings as they were.
- **To stop:** the same button that started it, now orange.

## The apps
| App | How to use it | Files |
|---|---|---|
| **FT8 / FT4 / FT2** | Touch a CQ line twice to answer it. `CQ` calls and completes contacts. `STOP TX` stops. The mode button goes through the three modes. `MENU > SETTINGS`: UTC offset, audio tone, retries | `FT8LOG.ADI`, `FT8FREQ.TXT`, `FT8.SET` |
| **JS8** | Typed messages, compatible with JS8Call. Touch a message to answer it: the keyboard opens with that callsign. `CQ` calls, `HB` sends a heartbeat, `SNR` gives a signal report. Yellow is for you, blue is yours, grey is still arriving. Left button: speed (you only hear stations at the same one; most use `NORMAL`). Nothing is ever sent automatically. `JS8.BIN` must be in the `IC-7300` folder | `JS8.TXT` |
| **CW, RTTY, PSK, Olivia** | Left button: mode list. `TX`: keyboard. Touch the tone (`Hz`) to look for another RTTY or PSK station. RTTY is AFSK: keep the radio in USB, not in RTTY. CW is keyed by the radio at its own speed | `CW.TXT`, `RTTY.TXT`, `PSK.TXT`, `OLIVIA.TXT` |
| **SSTV and fax** | Pictures are received and saved by themselves. `MENU > TRANSMIT` sends the last one, or your own `SSTVTX1.BMP` to `SSTVTX9.BMP` (24-bit BMP) | `SSTV_date.BMP`, `FAX_date.BMP` |
| **WSPR and calibration** | The list comes every two minutes. `TX`, check the data, `START`: it begins at the next even minute. The announced power does not change the radio's. `CALIBRATE` measures your frequency error with a time station and corrects nothing | `WSPR.TXT` |
| **NAVTEX** | Choose 518, 490 or 4209.5 kHz in `BAND`. Receive only | `NAVTEX.TXT` |

## Clock
FT8, FT4, FT2, JS8 and WSPR need the radio's clock to be right, within a second. FT8, FT4, FT2 and JS8 then fine-tune themselves from several
stations heard. The radio's own clock is never changed.
