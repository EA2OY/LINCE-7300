# App guide

*[Esta guía en español](USO.md) (more detailed)*

Hold `QUICK` and touch an app to open it. Do it again to close it, or use `CLOSE APP` in its menu. The apps use the lower part of the
screen, so turn the spectrum scope off and close the radio's menus. The list has three pages. First: FT8, CW/RTTY/PSK/Olivia, JS8 and SSTV. Second: WSPR, JTTY, NAVTEX and MORSE. Third: JUEGOS (games), PANELES and ANTENA. Files go to the `IC-7300` folder of the SD card.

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
| `IDIOMA / LANGUAGE` | Language, big screen and green text |
| `HELP` | How to use that app, by topics. Also in MORSE, JUEGOS, PANELES and ANTENA |

**Big screen:** 13 lines instead of 5, with the frequency in small digits at the top. The dial works as usual. Touch that top line to go back.
The normal screen returns by itself while transmitting, so you can see the meters. In FT8, just touch the list.

Check that you may use a frequency, and that it is clear, before you transmit.

## Transmitting
- **Radio:** USB, `COMP` off, `TBW` wide, very little ALC. CW is different: radio in CW with `BK-IN` on.
- **Power:** JS8, JTTY, RTTY, PSK, Olivia, SSTV and WSPR transmit without breaks. Stay at half power or less and watch the temperature.
- **`PREPARING SD`:** the app writes a silent voice file to the card first. It borrows a voice memory and leaves your recordings as they were.
- **To stop:** the same button that started it, now orange.

## The apps
| App | How to use it | Files |
|---|---|---|
| **FT8 / FT4 / FT2** | Touch any line twice to call that station. `CQ` calls and completes contacts. `STOP TX` stops. The mode button goes through the three modes. Orange: for you; pink: a watched station; light blue: a CQ; grey: already worked on this band and mode; yellow with `*`: a new country. `MENU > SHOW`: everything, CQ only, or CQ from stations not worked yet. `MENU > SETTINGS` (three pages): UTC offset, audio tone, find a free spot to transmit, directed CQ, even or odd slot, retries, and `AUTO ANSWER`: works those who call you and any new CQ by itself. You choose whether it answers `CQ DX`, after how many transmissions it stops if nobody touches the screen (20 by default, or never) and after how many failed contacts it leaves a station alone. Auto answer is off every time the app starts, and also stops with `STOP TX` or on a mode or band change. Stay at the radio: unattended transmission is not allowed in many countries. `ASSISTED DECODE` (on) uses what is already known of a message to read weaker signals. `HOUND` is for expeditions in Fox mode (not SuperFox): turn it on, touch the expedition twice, and it calls above 1000 Hz, answers on their tone and ends without 73; off every time the app starts. `FT8VIG.TXT`: watched stations, one per line (`EA8ABC`, `EA8*`), or `-EA8ABC` to hide one | `FT8LOG.ADI`, `FT8FREQ.TXT`, `FT8VIG.TXT`, `FT8.SET` |
| **JS8** | Typed messages, compatible with JS8Call. Touch a message to answer it: the keyboard opens with that callsign. `TEXTS` on the keyboard has CQ, HB, SNR, 73 and your own. Yellow is for you, blue is yours, grey is still arriving. `MENU > HEARD, INBOX`: stations heard (touch one to ask `SNR?`, `GRID?`, `HEARING?`... these are sent at once), messages left for you with `MSG`, and `AUTO`, which answers what you are asked. `AUTO` is off every time the app starts, never answers group calls and stops after an hour without a touch. Left button: speed (you only hear stations at the same one; most use `NORMAL`). `JS8.BIN` must be in the `IC-7300` folder | `JS8.TXT`, `JS8BUZON.TXT` |
| **CW, RTTY, PSK, Olivia** | Left button: mode list. `TX`: keyboard. Touch a received callsign to get the texts ready to answer it. CW, RTTY and PSK read up to six stations at once: in RTTY and PSK, touch the tone (`Hz`) to see the list and touch a text to follow that one. In the list, touching the Hz of a row moves the dial to centre that signal. `RSID` in `MENU`: when fldigi's mode announcement is heard, the app switches to that mode and tone (`RX`, the default); `RX + TX` also sends it before your own transmissions. RTTY is AFSK: keep the radio in USB, not in RTTY. CW is keyed by the radio at its own speed | `CW.TXT`, `RTTY.TXT`, `PSK.TXT`, `OLIVIA.TXT` |
| **JTTY** | Keyboard text with weak signals, the new WSJT-X mode, still subject to change. No clock needed. Radio in USB; 14090 and 7090 kHz are WSJT-X's suggestions, the other bands are LINCE's choice. Touch a callsign to answer it, or `TX` to type, up to 80 letters (about 5 every 2 seconds; callsigns, `CQ` and reports are compressed). First button: everything, or CQ and mine. Checked against another program (OpenX6100), not with WSJT-X on the air | `JTTY.TXT`, `TEXTJTTY.TXT` |
| **SSTV and fax** | Pictures are received and saved by themselves. `MENU > TRANSMIT` sends the last one, or your own `SSTVTX1.BMP` to `SSTVTX9.BMP` (24-bit BMP). `TEXT` chooses what is written on it (CQ, answer, report, 73, your own) and turns FSKID on or off. `MENU > GALLERY`: saved pictures. In FAX mode, `MENU > FAX SCHEDULES`: next maps from Hamburg and Northwood, UTC; touch one, then a frequency | `SSTV_date.BMP`, `FAX_date.BMP`, `IMAGENES.TXT`, `FAXHORA.TXT` |
| **WSPR and calibration** | The list comes every two minutes. `TX`, check the data, `START`: it begins at the next even minute. The announced power does not change the radio's. `BAND HOPPING`, in `MENU`, chooses bands to listen on and, separately, to transmit on (none by default): your antenna must suit all of them. `BEACONS` listens to the 18 NCDXF/IARU beacons and shows which bands are open. `CALIBRATE` measures your frequency error with a time station and corrects nothing | `WSPR.TXT` |
| **NAVTEX and DSC** | Choose 518, 490 or 4209.5 kHz in `BAND`, or a DSC frequency for digital calls from ships. `MENU` chooses message types and stations; safety messages always show. Receive only: it does not replace a ship's safety equipment | `NAVTEX.TXT`, `DSC.TXT` |
| **MORSE** | Trainer, through the speaker; it never transmits. `LETTERS` starts from zero with two letters and adds two more after 18 right out of 20. `GROUPS OF 5`, `WORDS` and `CALLSIGNS`: type what you hear and press `OK`; right goes 1 wpm up, wrong goes 2 down; `AGAIN`, or `OK` with nothing typed, repeats it for half the points. `PILE-UP`: three stations at once for three minutes; type a piece and only those with it answer. Silent while VOX is on, so that the microphone cannot key the radio | `MORSE.REC`, `LINCESON.WAV` |
| **PANELES** (panels) | Changes the face of the radio. Three styles: **Y**, the two VFOs side by side; **K**, needle meter and waterfall; **X**, two meters and a large frequency. `3D` shows the scope in relief, and `MULTI` shows the audio: its wave and its tones. In `SETTINGS` you can show one VFO only. The radio's dial, knobs and keys work as usual. Touch a digit (top half up, bottom half down), the Hz (keypad, Y and X), the scope, the small frequency (A/B) or the meter. Many keys open a window over the scope: touch an option, or touch outside to close it. `DISP` (Y) changes between two VFOs side by side, two up and down, and one. `EXPAND` (X) and `EXTEND` (K, with `MORE`) make the scope larger. `FUNC` (Y and X) shows all the functions with their values, in three pages; a level opens a window with `-`, `+` and a bar. `MENU` (K) and `FUNC` also open: receive (PBT, notch, AGC time), transmit, CW, FM tones, split and RIT, memories, scan, keypad, scope, meters, equalizer, levels and settings. While you transmit, only the level bars work. The app never transmits. `MENU`, `FUNCTION`, `QUICK`, `M.SCOPE` or `MULTI` show the radio's own screen; touch `PANEL` to return | `PANELES.SET` |
| **ANTENA** (antenna analyzer) | **It transmits to measure,** only after you touch `TRANSMIT, MEASURE`, and it needs your callsign. First time: dummy load, RTTY, 10 W; open `OPTIONS`, `METERS`, transmit for a few seconds and check that `SWR, APP` and `SWR, RADIO` agree. Disconnect any amplifier. `BAND` draws the SWR curve with two markers; `ALL` shows the best point of each band; `ADJUST` says how much to lengthen or shorten a wire; `DATA` gives return loss and reflected power; `CARD` keeps eight curves to compare. 10 W as supplied (5, 20 or 30 too), tones shorter than one second, twice as long at rest. It stops with high SWR, no power, too much power or heat, or when you touch the screen, a key or the PTT. Then it restores the radio's settings. No phase, so no R, X or Smith chart | `ANTENA1.CSV` to `ANTENA8.CSV`, `ANTSONDA.CSV` |
| **JUEGOS** (games) | 32 games in four groups: action, board, puzzle and radio. Each one explains itself first. Play by touch, or with the radio's own controls, which change nothing on the radio meanwhile: main dial, `MULTI` (up/down; push it to drop, flag or undo), TWIN PBT and `MENU`/`FUNCTION` (left/right), `▲` `▼`, `M.SCOPE` (action), `QUICK`, a short press (drop, flag or undo), `XFC` (pause). `DIAL 1`-`5` in the list sets how fast the dial responds. Blocks has two modes, picked on its cover: `CONTINUOUS` keeps the well when the level goes up, `NORMAL` empties it. Your own music for Blocks: `BLOQUES1.WAV` to `BLOQUES4.WAV` (levels), `BLOQINI`, `BLOQFASE`, `BLOQBAIL` and `BLOQFIN.WAV`; uncompressed, 8 or 16 bits, best mono at 8000 Hz. `NEW` restarts, `QUIT` or EXIT goes back to the list, the speaker button sets the volume. Never transmits; silent while VOX is on | `JUEGOS.REC`, `LINCESON.WAV`, `BLOQ*.WAV`, `BLOQUES.TXT` |

## Texts, contact data and log
The same in CW, RTTY, PSK, Olivia, JS8 and JTTY, on the keyboard's bottom row:

- `TEXTS`: twelve ready-made texts, filled in with your data and the other station's. `CHANGE` edits them on the radio; on a computer, edit `TEXTOS.TXT`
  (`TEXTJS8.TXT` for JS8, `TEXTJTTY.TXT` for JTTY). Delete the file to get the original ones back. Nothing is sent until you press `SEND`.
- `LAST`: brings back the last text sent. `CQ REP`: calls with the first text, waits and calls again, up to the number of times you choose.
- `DATA`: callsign, name, reports and contest numbers. `LOG IT` adds the contact to `LINCELOG.ADI`, in UTC, and your contest number goes up by one.

The arrows move the cursor; you can also touch the text. `SYMBOLS` shows the signs; those the mode cannot send are dimmed.

## Clock
JTTY does not need the clock. FT8, FT4, FT2, JS8 and WSPR need the radio's clock to be right, within a second. FT8, FT4, FT2 and JS8 then fine-tune themselves from several
stations heard. The radio's own clock is never changed.
