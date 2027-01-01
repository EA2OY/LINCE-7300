# App guide

*[Esta guía en español](USO.md) (more detailed)*

Hold `QUICK` and touch an app to open it. Do it again to close it, or use `CLOSE APP` in its menu. The apps use the lower part of the
screen, so turn the spectrum scope off and close the radio's menus. The list has nine pages. Files go to the `IC-7300` folder of the SD card.

## First time
The apps start in English. To change to Spanish, touch `LANGUAGE / IDIOMA` in the menu or the settings of any app. It is saved, and it applies to all the apps. Your callsign is asked for when you want to transmit. If `MY CALL` is set on the radio it is
already filled in, so just press `OK`. Language, callsign and grid are shared by all the apps (`LINCE.SET`). Nothing is transmitted
without a callsign.

## The menu, the same in every app
`MENU` is at the bottom right. In FT8, touch the list first to open the full screen.

| Button | What it does |
|---|---|
| `BAND` | Sets the radio to the usual frequency and mode. `AUTO FREQUENCY` is here too |
| `CALLSIGN`, `GRID` | Your details |
| `IDIOMA / LANGUAGE` | Language, big screen and green text |
| `HELP` | How to use that app, by topics. All the apps have it |

**Auto frequency:** when you open the app or choose another mode, the radio goes to the nearest working frequency. It does it once; then the dial is yours. If you are already on a frequency of that mode, it does not move. Turn it off in `BAND`, `AUTO FREQUENCY`. In FELD-HELL and APRS it is in the frequency button.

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
| **WXFAX** (weather fax) | Receives weather maps. `STATIONS`: touch a frequency and the app tunes the radio. It waits for the start tone, receives the map and saves it. With no map, the screen shows the sound: keep the fax between `BLACK` and `WHITE` with the dial (10 Hz steps). `START`: a map that has already started; `ALIGN` and drag it if it is cut in two. `SCHEDULE`: what the station sends, in UTC; touch a map to set a daily timer (keep the app open). `MAPS`: saved maps. 18 stations; data from the NOAA document of March 2025. Never transmits | `FAX_date.BMP`, `WXFAX.SET` |
| **FILES / ARCHIVOS** | File manager for the SD card. Browse folders or see all the photos, sounds, logs or texts. Hold your finger on a file to select, then `COPY`, `CUT`, `PASTE`, `DELETE` or rename. No recycle bin. Opens BMP, PNG and JPG photos (not progressive JPG), WAV recordings with their wave, ADIF logs as a table with search, CSV tables, texts, and any file as bytes. Do not delete `MODS` | |
| **RACING / CARRERAS** | `TRIP`: five stages against the clock. `RACE`: three laps against seven cars, six tracks. Touch the left or right side to steer, the bottom centre to brake. On the radio: the dial is the wheel (`SETTINGS` can reverse it), `MENU`/`FUNCTION` steer, `SPLIT` brakes, `V/M` is the handbrake. `A/B` accelerates and the memory arrows change gear, if you turn off the automatic modes in `SETTINGS`. `EXIT` pauses. Separate volumes for music and effects. Needs `COCHES.BIN` in `IC-7300` | `RACING.SET` |
| **DOOM** | The 1993 game. **The game file is not included:** copy a WAD to the `IC-7300\DOOM` folder of the card. `DOOM1.WAD`, the shareware version, is free; `DOOM.WAD`, `DOOM2.WAD` and Freedoom files should work too (only `DOOM1.WAD` has been tested). Screen: stick on the left, `FIRE`, `USE` and `GUN` on the right, pause and map in the top corners. With the stick, the gun fires by itself at a monster in front of you. Radio: `SPLIT` fires, `A/B` opens doors, `V/M` changes the weapon, `ΔTX` map, the dial or `NB`/`NR` turn, `P.AMP`/`NOTCH` walk, `MENU`/`FUNCTION` step sideways, `EXIT` pause. You can change the keys in `KEYS`. Four saves for each WAD, and one more when you leave. Needs `DOOM.BIN` in `IC-7300` | `DOOM\SAVES`, in `IC-7300` |
| **EMULA** | Emulator for NES, Game Boy, Game Boy Color, Master System, Game Gear and Mega Drive. **No games are included:** copy your own to the `IC-7300\ROMS` folder of the card. `SPLIT`, `A/B`: B, A (on Sega: A, B); `V/M`: C; `RIT`, `ΔTX`, `CLEAR`: X, Y, Z; memory arrows: up START, down SELECT; `NB`/`NR`: left/right; `P.AMP`/`NOTCH`: up/down; `EXIT`: pause. You can change them in `SETTINGS`. The screen sees only one finger: to walk and jump, put the left thumb on the screen pad and the right thumb on the keys at the far right. Four saves per game with a picture, plus one when you leave. Not every game works. If the radio is too slow for a game, the app draws fewer pictures. The counter in `SETTINGS` shows the pictures per second and the game speed in % | `ROMS\SAVES` |
| **PANEL Y, PANEL K, PANEL X** | They change the face of the radio. Three apps: **Y**, the two VFOs side by side; **K**, needle meter and waterfall; **X**, two meters and a large frequency. `3D` shows the scope in relief, and `MULTI` shows the audio: its wave and its tones. In `SETTINGS` you can show one VFO only. The radio's buttons work on the panel: `P.AMP` (hold: attenuator), `NB`, `NR`, `NOTCH` and `VOX` (hold: level), `MULTI` (turn: level; push: next level; hold: scope reference), `MENU`, `FUNCTION`, `M.SCOPE` and `QUICK` (levels). The dial, TWIN PBT, `A/B`, `SPLIT`, `RIT` and the memory keys work as usual. Touch a digit (top half up, bottom half down), the Hz (keypad, Y and X), the scope, the small frequency (A/B) or the meter. Many keys open a window over the scope: touch an option, or touch outside to close it. `DISP` (Y) changes between two VFOs side by side, two up and down, and one. `EXPAND` (X) and `EXTEND` (K, with `MORE`) make the scope larger. `FUNC` (Y and X) shows all the functions with their values, in three pages; a level opens a window with `-`, `+` and a bar. `MENU` (K) and `FUNC` also open: receive (PBT, notch, AGC time), transmit, CW, FM tones, split and RIT, memories, scan, keypad, scope, meters, equalizer, levels and settings. While you transmit, only the level bars work. The app never transmits. Hold `MENU` to see the radio's own screen; touch `PANEL` to return | `PANEL_Y.SET`, `PANEL_K.SET`, `PANEL_X.SET` |
| **ANTENA** (antenna analyzer) | **It transmits to measure,** only after you touch `TRANSMIT, MEASURE`, and it needs your callsign. First time: dummy load, RTTY, 10 W; open `OPTIONS`, `METERS`, transmit for a few seconds and check that `SWR, APP` and `SWR, RADIO` agree. Disconnect any amplifier. `BAND` draws the SWR curve with two markers; `ALL` shows the best point of each band; `ADJUST` says how much to lengthen or shorten a wire; `DATA` gives return loss and reflected power; `CARD` keeps eight curves to compare. 10 W as supplied (5, 20 or 30 too), tones shorter than one second, twice as long at rest. It stops with high SWR, no power, too much power or heat, or when you touch the screen, a key or the PTT. Then it restores the radio's settings. No phase, so no R, X or Smith chart | `ANTENA1.CSV` to `ANTENA8.CSV`, `ANTSONDA.CSV` |
| **GAMES / JUEGOS** | 32 games in four groups: action, board, puzzle and radio. Each one explains itself first. Play by touch, or with the radio's own controls, which change nothing on the radio meanwhile: main dial, `MULTI` (up/down; push it to drop, flag or undo), TWIN PBT and `MENU`/`FUNCTION` (left/right), `▲` `▼`, `M.SCOPE` (action), `QUICK`, a short press (drop, flag or undo), `XFC` (pause). `DIAL 1`-`5` in the list sets how fast the dial responds. Blocks has two modes, picked on its cover: `CONTINUOUS` keeps the well when the level goes up, `NORMAL` empties it. Pieces fall smoothly, and when one touches the floor you have half a second to move or turn it. Your own music for Blocks: `BLOQUES1.WAV` to `BLOQUES4.WAV` (levels), `BLOQINI`, `BLOQFASE`, `BLOQBAIL` and `BLOQFIN.WAV`; uncompressed, 8 or 16 bits, best mono at 8000 Hz. Sixteen games have `2 PLAYERS` on their cover. Player 1 uses the left hand: TWIN PBT, `MENU`/`FUNCTION`, `P.AMP`/`NOTCH` (up/down), `M.SCOPE` (button), `QUICK` (strong). Player 2 uses the right hand: main dial, `RIT`/`CLEAR`, `MULTI` or `▲` `▼` (up/down), `A/B` (button), `SPLIT` (strong). Two USB pads through LINCE-BUS also work. Board games show whose turn it is; two-player games keep no record. `NEW` restarts, `QUIT` or EXIT goes back to the list, the speaker button sets the volume. Never transmits; silent while VOX is on | `JUEGOS.REC`, `LINCESON.WAV`, `BLOQ*.WAV`, `BLOQUES.TXT` |
| **LQ8 / LQ4 / LQ2 / LQ16** | HB9IPH's modes. The app works like FT8, with the same buttons. Slots of 15, 7.5, 3.75 and 30 seconds. LQ16 hears signals 3 dB weaker than LQ8 and transmits for 25 s without a stop: lower the power. Only stations in the same mode understand you | `FT8LOG.ADI`, `LQFREQ.TXT`, `LQ.SET` |
| **FELD-HELL** | Text painted on the screen; your eye reads it. Touch the signal in the spectrum. If the text is slanted, touch `-` or `+`. `TEXTS` transmits; touch the screen to stop | `LINCELOG.ADI` |
| **APRS** | `FREQ.` sets the radio: 300 baud on HF, 1200 on FM. `HEARD`: stations, distance and bearing. `MESSAGES`: sent up to 5 times, until `DELIVERED`. It does not transmit until you touch `TX NO` and confirm | `LOG\APRS.TXT` |
| **VOICE / FONIA** | Always keeps the last minute of reception: `-10 s`, `-30 s`, or touch the wave. `SAVE` makes a WAV. Put your voice messages in the `VOZ` folder and touch one to transmit it. `REPEAT` sends it again and again, 100 times at most | `CLIPS\`, `VOZ\` |
| **LOGBOOK** | Type everything on one line: `EA5TEST 59 57 ES-0123 John`. Callsign first. For activations (POTA, SOTA, WWFF, LLOTA, WWBOTA), type `MY REFERENCE`; the bar counts what you still need. It exports the ADIF file; you upload it | `LINCELOG.ADI`, `LOG\` |
| **DX MAP** | World map with the grey line. Type a callsign, a prefix or a grid, or touch the map. The aerial map puts you in the centre and shows the bearing | |
| **SCANNER / ESCANER** | Choose a `RANGE` and touch `SCAN`. It stops where a signal is stronger than the noise. `SKIP`, `LOCK OUT`. `REC` saves each signal. Your own list goes in `SCAN.TXT`: `27185 AM CHAN 19` | `SCAN\`, `LOG\ESCANER.CSV` |
| **SELCAL** | Selective calls to aircraft on HF. Choose a zone and a frequency. Add names in `SELCAL.TXT`: `ABCD EC-ABC A330` | `LOG\SELCAL.CSV` |
| **TIME CHECK / RELOJ** | Compares the radio clock with CHU and WWV. `SET CLOCK` sets it from the Internet, with the ESP32: check the date and time, change the hours from UTC if needed, and touch `SET`. It waits for the next minute. Tested in the emulated radio | |
| **AUDIO LAB** | `AUDIO`: spectrum; touch a whistle, then set the notch. `TONES`: **transmits** one or two tones; use a dummy load. `ANTENNAS`: compares A and B. `SIGNAL`: draws the signal in time | `LOG\` |
| **PANEL I** | The fourth panel: two VFOs, bar meters and eight keys for the spectrum | |
| **EMULA NEO** (test) | `.NEO` cartridge games. **No games are included:** copy your own to `IC-7300\ROMS`. The BIOS is not necessary. `START` begins, `SELECT` is the coin. `A/B`, `SPLIT`, `V/M`, `RIT` are A, B, C, D. Large games run a little slow. Some games may not start | `ROMS\SAVES` |

## Internet, with an ESP32
Everything works without the Internet, except DX CLUSTER, LINCE WEB, the browser and VOACAP forecasts. With the ESP32, it works on EA2OY's radio.

1. Prepare an ESP32-S3 with [LINCE Web](https://github.com/EA2OY/Lince-Web). The firmware and the wiring are there.
2. Open FILES and touch the three dots.
3. Touch `LINCE-BUS ports` and choose `REMOTE`, `USB` or both.
4. Open LINCE WEB, touch `WIFI` and choose your network.

The ESP32 keeps the key of your WiFi. The keys of HamQTH, QRZ and eQSL stay on the card, not encrypted, in `LOGNET.SET`: do not lend that card. These three services have not been tested with real accounts.

| App | How to use it |
|---|---|
| **DX CLUSTER** | Touch the sources at the top; they add up (two clusters and all the websites). **Touch a spot: the radio goes to its frequency and mode.** Hold it to see more. Green callsign: not in your log. White: worked on another band. Grey: worked on this one. `FILTERS`: bands, modes, continents, activations, not worked. `SPOT` sends one, and asks first |
| **WEB BROWSER / NAVEGADOR** | Touch a favorite, or type at the top: words search in FrogFind, an address opens. Drag to scroll. `A-` and `A+`, or a double touch, change the text size. Hold a link to save it. The small frame is a picture. `EXIT` goes back. No JavaScript, video or logins. Only the first 64 KB of each page; `SHOW IT SIMPLIFIED` uses FrogFind, which sees the address. Do not type passwords or private data |
| **LINCE WEB** | Controls the ESP32: `STATUS` (QR code for your phone), `WIFI`, `SETTINGS` (change the factory keys) and `REMOTE` (ports for a computer). Do not open those ports to the Internet in your router |
| **All the digital modes** | Exact time from the Internet |
| **LOGBOOK** | `INTERNET`, in the activations page: name and city of a callsign, and eQSL upload, which asks first |
| **DX MAP, APRS, TIME CHECK** | Who hears you (PSK Reporter), APRS-IS stations in blue (it sends nothing), and the solar data |
| **VOACAP** | Day/night world map and real VOACAP HF propagation forecast (80m to 10m and 24-hour UTC matrix) to any country. Touch a country or `FIND`; set grid, power, antenna, mode and short/long path in `STATION` (`VOACAP.SET`). Queries the public `fetchBandConditions.pl` endpoint at `ohb.hamclock.app` ([Open HamClock Backend](https://github.com/openhamclock/voacap-service)); idea inspired by [OpenHamClock](https://github.com/accius/openhamclock). Never transmits |

## Keyboard, mouse and pads (LINCE-BUS)
The radio has no connector for a USB keyboard. You need an ESP32 with [LINCE Web](https://github.com/EA2OY/Lince-Web), connected to `REMOTE` or to the USB port. It works on EA2OY's radio.

To switch it on: FILES, three dots, `LINCE-BUS ports`. It is off by default. Leave it off if you do not use it: that cable can write to the card.

The mouse is the finger, the wheel is `MULTI`, `Esc` is `EXIT`. In the text modes, `F1` to `F12` write your texts and **`Enter` transmits**. Protocol: [LINCE-BUS.md](LINCE-BUS.md) (in Spanish).

While you play, the spectrum scope, `NB`, `NR` and the auto notch are off. They come back when you leave. After a power cut in a game, switch them on yourself.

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
