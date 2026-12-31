# Tab5 X20P RTK Dashboard v0.7.8 (power-gated jog diagnostic)

## v0.7.8: 15 degree jog, power gate

With all peripherals connected, the +5 degree test reported +3.4 degrees at OFF and the position returned past the start afterward; user did not see physical motion. Reported VIN 4.15 V and an earlier Tab5 brownout mean do not increase current with the existing low-voltage supply. Correct supply first, preferably an independent regulated 5 V Grove supply with common GND and the Tab5 EXT5V wire disconnected. With power off, disconnect the pointer. The serial J test remains one-shot per boot and requires five samples at or above 4.40 V over ~500 ms, plus another check before enable. Low VIN blocks the test. This conservative measured-VIN threshold is a project bench-test decision, not manufacturer UVLO. Jog +15 degrees at 100mA position-loop limit, with 700 ms nominal timeout, position/speed/status/VIN checks while energized and OFF readback before final/settled logs. Brownout or bus failure can still prevent software stop; disconnect motor power immediately on unexpected movement. AB drive remains disabled. PC math tests only; target build and hardware not verified.

## v0.7.7: measured position scale and one-shot jog

The user manually turned the unloaded shaft about 90 degrees; v0.7.6 reported +0.99 degrees, i.e. a raw change of about 9900. Use 100 raw/degree for this device rather than the previous 10000 (official documentation differs). Target sweep and readback guards are rescaled; AB automatic drive is still disabled by default. After uploading with motor disconnected, power off and reconnect with pointer removed. In R:CHK, send uppercase J once through the 115200 serial monitor for a single +5 degree jog with 50mA limit, nominal 700ms maximum drive time, and position/speed/mode/error checks. The actual timeout can be longer if I2C blocks; be prepared to disconnect motor power immediately. Output is disabled and checked after the jog; no repeated jog until reboot. Report physical motion and [ROLLER JOG] or [ROLLER] FAULT logs. If the device moves unexpectedly or fails to stop, disconnect motor power. Do not enable AB tracking until the position command and feedback scale are validated. PC math tests only; target hardware/build unverified.

## v0.7.6: runaway diagnosis (auto-drive disabled)

A continuous rotation was reported with v0.7.5. Disconnect motor power and remove the pointer before any further test. In this version RTK_ROLLER_DIAGNOSTIC_ONLY defaults to 1: output is kept OFF, no guidance target or enable command is sent. R:CHK and serial diagnostic values (raw actual/target, angle, speed, mode, output, VIN, current, status/error) allow passive feedback verification. Do not disable diagnostic mode until the cause has been identified and the guarded driver has been tested. A future normal drive mode additionally checks actual position, motor speed and target readback, but these checks do not guarantee a physical stop if the bus/driver fails. Firmware and hardware integration remain unverified.

## v0.7.5 Roller485-Lite physical needle (Ext.Port1; normal mode specification)

- Hardware-tested standalone v3: G0 SDA, G1 SCL, EXT5V, GND, 0x64 at 100 kHz.
- Port A G53/54 remains Cat.M UART. G49 and G50 are untouched. No changes to configuration files, work-history, GNSS USB, or BLE.
- Guidance / full-meter: same travel-relative error as the on-screen meter; physical range +/-15 cm = +/-90 degrees, saturated at endpoints. At -15 cm the left needle angle is -90 degrees (270 degrees modulo 360), at 0 cm it is 0, and at +15 cm it is +90. No wrap through the lower half; outside the range hold the corresponding endpoint. The entire screen is rotated 180 degrees compared with v0.7.4. The display keeps its original +/-50 cm, +/-135 degree scale. Manual D, automatic turns, Zero, width, offset and SHP all affect the same source result.
- 100 mA motor-loop current limit (not a guarantee of 5V supply current). A separate low-priority task updates the newest value at nominal 5Hz. Invalid/no AB or stale GNSS or exiting guidance disables motor output. The independent command freshness limit is 700 ms.
- Status badge R:RUN (tracking), R:OFF (no valid guidance), R:INI (initializing), R:-- (absent/disabled), R:ERR (fault). If STOP cannot be confirmed, unplug motor power if unsafe; a disconnected I2C cable cannot guarantee a stop. Faults latch until reboot; no automatic re-enable after communication errors. An absent device at boot does not prevent navigation; reboot after connecting it.
- Before powering up, manually align the unpowered physical needle with the center mark, and keep it clear of obstructions. Startup readback is used as zero, as in the verified standalone test. Zero on the existing keypad adjusts the AB reference, not the mechanical origin. To invert the physical rotation independently, set POLARITY=-1 in RollerNeedle.h.
- Test without a pointer first, with the motor unloaded; verify Cat.M+GNSS+Roller supply voltage and current concurrently before field use. Do not connect HVIN to the motor. SDA/SCL must be 3.3V logic. To disable the feature at compile time set -DRTK_ENABLE_ROLLER=0.
- Test pure geometry / boundaries / freshness on PC: `g++ -std=c++17 tests/test_roller_needle.cpp -o test_roller_needle && ./test_roller_needle` (Windows: use g++ and .exe). Integrated target build and hardware test still required.

## Git management

Initial Git baseline: v0.7.3 (PC tests passed; integrated target / hardware
still to be confirmed). Older ZIP releases are retained separately.
Only source, tests, documentation, and the blank config.example.ini template
are tracked. Actual config.ini, SHP data, and build outputs are ignored.
See GIT_MANAGEMENT.md for the Japanese workflow.

## Windows / VSCode pioarduino

Use an ASCII-only, short path (e.g. F:/PIO/Tab5RTK_v040).
Current SDK: pioarduino 55.03.37, Arduino Core 3.3.7 / ESP-IDF 5.5.2,
core_dir=C:/pio-tab5-ble, variant=m5stack_tab5 (same settings as the
successful standalone BLE test). M5GFX 0.2.30 / M5Unified 0.2.23,
TinyGSM 0.12.0 remain unchanged. Keep the fully user-verified v069 as rollback; retain v068/C:/pio-tab5 too.

IMPORTANT: v071 reads the single `config.ini` at the root of the FAT32
microSD card. Do NOT copy the previous firmware's config/RainConfig/
WorkHistoryConfig/BleKeyConfig headers into this version. Copy the tracked config.example.ini to your own PC as config.ini,
fill it locally, copy it to the SD card, keep it private (ignored by Git),
and insert the card before powering on. No secrets need to be compiled into the firmware.
Keep the old working firmware as a rollback.

    pio run -e tab5_rtk
    pio run -e tab5_rtk -t upload
    pio device monitor -b 115200

Use tab5_usb only for modem-free USB diagnostics.
USB CDC, RTCM queue/CRC and NTRIP protocol remain as before; v0.6.6 adds a second TCP socket and serialized HTTPS upload to the LTE task.
Connect Cat.M Unit to PORT.A, EVK-X20P to USB-A after startup.


## v0.7.3: center-bottom full-screen time

The full-screen meter displays the Japanese-time clock below the RTK status,
centered at x=640, y=634, Font0 size 4 (HH:MM:SS). The time zone is still
UTC+9, but the JST label is omitted from every screen, including the unset
placeholder (--:--:--). The clock overlays the dial face and its cache is
invalidated whenever the needle/dial redraws, so it remains visible even
when the deviation changes within the same second. Other positions,
all GNSS/SD/network/BLE features and config.ini are unchanged.
18 PC tests passed; actual target build and rendering still need confirmation.

## v0.7.2: Japanese standard time clock (JST)

The clock uses EVK-X20P NAV-PVT validDate, validTime and fullyResolved UTC
to sync the ESP32 system clock, re-synchronizing every 60 seconds when valid
data is available. Display format JST HH:MM:SS, UTC+09:00 (24-hour, no DST).
Before the first successful sync the display reads JST --:--:--.
After GNSS loss, the internal system clock continues until GNSS resynchronizes
or Tab5 is rebooted; this holdover may drift. No internet or additional RTC
required. The original UTC system clock and InfluxDB/TLS UTC timing are
preserved; only the displayed value has the JST offset. Negative NAV-PVT
nano offsets are normalized before settimeofday to avoid invalid timeval.
The clock is displayed on Dashboard, Guidance, Guidance Fullscreen,
Diagnostics, Rain and machine/work settings, and remains visible during SHP.
Existing cache redraws it only when the displayed second changes or the
screen is redrawn. Existing config.ini can be used unchanged.

18 PC tests passed including JST conversion at midnight/year boundary,
not-yet-synchronized display, nanosecond normalization, sync interval,
and UI cache across the four base screens. v072 target build/actual screen
rendering and GNSS clock sync remain untested on hardware.

## v0.7.1: unified SD config

Copy config.example.ini as config.ini to the microSD root, alongside the existing SHP
directory (not inside SHP). FAT32, UTF-8 (BOM optional), CRLF or LF.
Fill in the values from the old configuration headers locally:
- config.h: APN, NTRIP_HOST/PORT/MOUNT/REQUIRE_AUTH/USER/PASSWORD,
  CATM_RX_PIN=54 and CATM_TX_PIN=53 (fixed Tab5 PORT.A wiring),
  CATM_BAUD and LOG_NMEA.
- WorkHistoryConfig.h: influxdb_host, influxdb_database, influxdb_token,
  influxdb_org, influxdb_measurement.
- RainConfig.h: yahoo_api_appid and line_messageAPI_access_token (reserved).
- BleKeyConfig.h: BLEKEY_NAME and BLEKEY_ADDRESS (empty = auto search).
Existing machine/work selection and AB SAVE/LOAD still use their own NVS;
they are runtime selections, not cloud configuration.

Format is flat, case-sensitive key=value, one per line. No INI sections or
quotes; whitespace around key and value is trimmed. # and ; start comments
only on their own lines; '=' and '#' inside a value are literal. Blank
credentials remain blank; do not type placeholder asterisks or quotes.
Boolean values true/false or 1/0. Entries missing from a nonempty valid file
use the built-in non-secret defaults. Duplicate, unknown or invalid entries
reject the complete file, with line number but no values in serial logs.
File max 8192 bytes, line max 1024 bytes; each field has a fixed bound.
Keep the supplied CATM pins for Tab5. HTTPS Influx host only.

Startup mounts SD using the established SDMMC slot0/LDO4 4-bit/1-bit fallback,
reads and closes config.ini, unmounts, then starts BLE/USB/SD worker/modem.
The SHP worker later uses the same mount routine and LDO, never concurrently.
No file writes, format, NVS credential storage, or automatic hot reload.
Reboot after edits/insertion. On unreadable, missing or malformed config,
GNSS/touch/BLE run on non-secret defaults, the SHP lookup is still available
if SD is readable, and modem/network jobs are not started.
If config is valid but required NTRIP login is blank, modem also does not start.
If optional InfluxDB/Yahoo credentials are blank those individual features
are not configured, no token or request is printed. Rain and InfluxDB
otherwise still depend on an active NTRIP stream as in v070.
Dashboard shows CONFIG: SD OK / NO SD / NO config.ini / INVALID / READ ERROR.
Serial [CONFIG] reports line/reason and NTRIP/InfluxDB/Yahoo readiness only,
not credentials. SD settings are plaintext, so keep the card and edited copy
secure. Never send the filled file to chat or public repositories.

17 PC tests passed: existing 15 checks plus configuration parser and mock
shared SD config/SHP mount tests. Actual v071 cross-build and Tab5 startup
SD reading remain to be tested. The previous sections' header-copy
instructions are historical only.

## v0.7.0: Tab screen cycle, direct Night/Day

- Physical Tab (HID usage 0x2B): Dashboard → Guidance → Guidance Fullscreen
  → Diagnostics → Dashboard. Cycles from the currently displayed base screen,
  including after a touchscreen navigation action.
- Physical / (keypad divide 0x54 or slash 0x38): select NightMode (brightness 45).
- Physical * (keypad multiply 0x55): select DayMode (brightness 255).
  These commands are explicit, not toggles. Holding a key triggers one command.
- Tab is ignored while the Rain, SHP, or work-profile modal is open; close the
  modal with its existing controls (Enter etc.) first. / and * work within
  these modals without losing selections or issuing another query.
- Diagnostics retains the established black layout; theme selections change
  its brightness and theme-aware buttons. Normal dashboard/guidance colors
  change as before.
- Existing digits, Enter, touch controls, BLE connection and all work/GNSS
  functions unchanged. Hardware/SDK configuration identical to verified v069.

15 PC tests passed, including the full cycle from each base screen, direct
mode selection and repeated input, modal preservation, AB/width checks,
and existing host/UI/SD tests. Integrated Tab5 build and physical new keys
not yet checked. If a physical key emits a nonstandard or modified HID
report, send the serial output or diagnose with the standalone HID test.

## v0.6.9: ELECOM TK-TBM023S BLE keypad

The standalone test proved encrypted bonding, reconnect and keyboard
notifications on Report ID 1 (8-byte keyboard input). The integration uses
only this characteristic (not consumer/system reports or boot duplicate).
No forced-authentication API call (unavailable in Arduino 3.3.7).
The real keypad reported encrypted=1, authenticated=0, bonded=1: encryption
and bond are required by this integration, but MITM authentication is not.
The remembered address in the test's keypadtest/peer NVS is reused if present.
If the unnamed device cannot be found, use the actual address from the test
(not an RSSI guess) in BleKeyConfig.h, or hold NumLock 3–4 s to re-advertise
with its name. Do not erase all NVS.

Physical mapping (touch layout and logical keys are not changed):

| Key | Action |
|---|---|
| 7 / 8 / 9 | Aset / Bset / Zero |
| 4 / 5 / 6 | S / W / D |
| 1 / 2 / 3 | Rain / -H / SHP |
| 0 | enter guidance from dashboard; toggle full-screen meter in guidance |
| Enter | close modal, cancel profile edits, return from full-screen meter |

Use NumLock numeric mode. Other keys are ignored. Avoid the 00 key: its
two zero reports may be interpreted as two presses, depending on device mode.
On dashboard, keys other than 0 are ignored. In Rain, 1 refreshes only
when not pending; Enter closes. In SHP, 3 or Enter closes. In the profile
selector only Enter cancels; touch is used to select and save. Other keys
are ignored during modal display. Standard fresh RTK FIX safeguards,
A replacement confirmation, and SHP work history behavior are unchanged.
BLE keys remain usable when showing debug position within guidance.

BLE scan/connect runs on an independent task. HID callback enqueues new
single-key presses; modifier/chord input, held keys, old session events,
events older than 500 ms and unencrypted/unbonded input are rejected.
Only main/UI loop calls keyAction. BLE OFF/WAIT/PAIR/ON/ERR and pairing PIN
are shown on the dashboard and guidance (outside full-screen modals;
PIN is also printed to serial). BLE ON means the encrypted bond and
keyboard subscription request were observed; verify actual key reception.
Automatic reconnect scans the same name/remembered address.

Hardware acceptance: test while stationary.
1. Boot Tab5 with X20P disconnected, observe SDK USB hub support and BLE.
2. Confirm BLE ON and number keys; turn keypad OFF/ON and confirm reconnect.
3. Plug X20P into USB-A; verify NMEA/UBX, satellites and RTK FIX.
4. Test Aset/Bset/Zero, width, manual direction and Rain/SHP using keypad.
5. Verify SD mount, InfluxDB (if configured), Cat.M/NTRIP and RTCM output.
6. Confirm touch still works when BLE is off; test power cycle.
   If USB fails, keep v068 as working rollback and send the log.
   Do not erase flash/NVS or update C6 firmware as part of this test.

Validation: 15 native PC tests (13 pure/host tests + mock UI + SD mock init/fallback) passed.
SDK target build and simultaneous BLE/USB/SD/LTE on Tab5 not verified here.
The following sections describe prior versions, not the current SDK.

## v0.6.8: Machine and operation profiles
Tap the machine label at the top left of the normal guidance screen or
the top right of the full-screen meter. Choose a machine and operation,
then press 適用・保存 (apply & save); 取消 cancels without changes.
The machine list and operation list are in Japanese. Tractor models:
トラクタ（ヤンマーホイール）, トラクタ（ヤンマーデルタ）, トラクタ（イセキセミクロ）.
The planter (田植機) automatically selects 田植, the combine (コンバイン)
automatically selects 収穫; incompatible operations are disabled.

Default widths:
- 田耕, 2回耕, 3回耕: 193 cm
- 荒代かき, 仕上げ代かき: 375 cm
- 田植: 180 cm
- 収穫: 150 cm

The initial selection on first installation is ヤンマーホイール / 田耕.
The selection persists in a separate NVS namespace (workprofile). Apply
resets width to the selected default, clears double width and pass lock,
preserves AB coordinates and current line offset. Manual width adjustment
and the previous AB SAVE/LOAD features remain (explicit LOAD restores its
saved width; Apply restores the operation default). On reboot, width
starts at the selected operation default.

SHP captures the confirmed selection at the instant of pressing it and
passes it with the asynchronous SD search and LTE job. Closing the popup
or changing selection later cannot change a queued history record.
InfluxDB bucket and measurement remain gpslog; name tag is the full
machine name and 作業 field is the selected operation. No credentials
changed. Existing Rain feature maintained.

## v0.6.7: Rain (Yahoo! JAPAN Weather API)
The +H key is replaced by Rain in both guidance layouts; -H remains unchanged.
Press Rain to capture fresh current position (HP RTK if available, otherwise
valid recent PVT/GGA), open a full-screen display and request one observation
plus six forecasts spaced 10 minutes apart. Values are rainfall intensity
(mm/h), not accumulated rainfall. The displayed clock is the API's observation
and forecast timestamp (JST), not artificially offset from the button press.
REFRESH requests the latest current position; CLOSE returns to guidance.
No automatic polling or LINE notifications.

Edit include/RainConfig.h locally: yahoo_api_appid is Yahoo! JAPAN Client ID
(required), line_messageAPI_access_token is a reserved unused setting.
Never publish credentials. InfluxDB settings remain unchanged.
Official endpoint: https://map.yahooapis.jp/weather/V1/place (GET, XML).
Reference: https://developer.yahoo.co.jp/webapi/map/openlocalplatform/v1/weather.html
The display includes Yahoo! credit. The same LTE/TLS socket as work history
is reused serially. Requires active LTE/NTRIP stream, valid UTC clock and
verified TLS. No TLS bypass. Network delay can affect RTCM reception.
13 PC host and mocked UI tests passed; coverage includes XML response, date/order/missing data, encoding, HTTP framing
and UI integration. LIVE Yahoo API/ESP32-P4 build and LTE coexistence untested.

## v0.6.6: SHP press -> InfluxDB Cloud work history

Edit `include/WorkHistoryConfig.h` locally (not the NTRIP config.h).
The ZIP has blank token and org; fill both before building. Use a token
with write access to the gpslog bucket only. Credentials are not displayed
in serial logs. Keep the edited file and built firmware private.

Defaults:
- HTTPS: https://us-east-1-1.aws.cloud2.influxdata.com
- Bucket: gpslog; measurement: gpslog
- Tag name: selected machine (initially トラクタ（ヤンマーホイール）)
- String fields: 作業 = selected operation, 圃場 = CHIBANN (the full UTF-8 DBF value)
- Timestamp: UTC Unix milliseconds when SHP is pressed, using Tab5 clock
  synchronized from valid, fully resolved EVK NAV-PVT UTC. If time is not
  available, no write is made.
- Endpoint: POST /api/v2/write?org=...&bucket=gpslog&precision=ms
  Success is HTTP 204. Example (timestamp is illustrative):
  `gpslog,name=トラクタ（ヤンマーホイール） 作業="田耕",圃場="東浦1" 1798502400000`

Each accepted SHP search is one event. A unique named field is required
(SHP geometry/boundary logic unchanged); overlapping fields, outside,
missing name, stale/no RTK, SD error -> no write. AB can be absent/invalid:
history depends on field identification, not AB loading. Existing RTK FIX
and FLOAT SHP eligibility is unchanged. Closing the popup does not cancel
an accepted SD search or its upload. No periodic or continuous logging.

The same Cat.M Unit / SIM7080 LTE connection is used; a second plain TCP
socket carries ESP32-side mbedTLS HTTPS with ESP-IDF certificate bundle,
SNI/hostname and certificate verification required; never use unverified
TLS. If the bundle is not enabled, fail closed. All AT calls remain in the
LTE/NTRIP task, and available RTCM is pumped between TLS socket I/O calls.
It is possible for a slow modem TCP open, socket write/read or TLS handshake
to temporarily delay RTCM. Simultaneous socket and TLS behavior on the
actual SIM7080 firmware has not yet been verified.
Requires active LTE/NTRIP streaming; USB diagnostic build cannot send.
Four pending jobs max, in RAM only; no offline storage/automatic retry.
A failed or ambiguous response is not automatically retried. If unsure
whether the write was accepted, check InfluxDB before pressing again.
The popup shows success/failure/config/no time/offline; closing it does
not prevent status in serial logs. Credentials and requests are not logged.

Verification: all 12 host tests passed, including new work history
eligibility, UTF-8 line protocol, escaping, URL encoding and UTC; hardware
build and real HTTPS write still need validation. Use the same existing
Windows build/upload procedure. See the Japanese usage guide for Flux.

## v0.4 display
- Position state, lat/lon, MSL altitude, speed, used SV, H/V accuracy from
  NAV-PVT (GGA only: HDOP, not a meter estimate).
- Sky plot from checksum-valid NMEA GSV or UBX NAV-SAT. NAV-SAT has priority
  while fresh; uses raw SV IDs, and a white outline marks used SVs in NAV-SAT.
- C/N0: strongest observed signal per satellite, top 15 (dB-Hz). With GSV
  repeated multi-signal observations are combined in a 1.5-second window.
  No claimed individual band strengths; per-band analysis is a future task.
- Data expires after 10 seconds. If the sky view is blank while positioning
  works, enable GSV or NAV-SAT output on X20P's native USB using u-center 2.
  This firmware does not modify any GNSS configuration.
- FIX rate: time in RTK FIX divided by time with a fresh position message
  (including NO FIX), since last USB connection; stale/disconnected time
  excluded. This is an approximate time-weighted statistic.
- LTE/NTRIP state, RSSI, RTCM valid frames, last message type, completed USB
  OUT transfers, time since last USB OUT (not receiver correction age),
  CRC/dropped/TX counters. Sent USB data is not by itself proof of GNSS use.
- Text update 5 Hz, graph update 1 Hz. Reusable PSRAM sprite for the graphs;
  direct draw fallback. Tap DIAGNOSTICS in the top right for the old textual
  display; tap DASHBOARD to return. The text display is fallback for screens
  smaller than 1280 x 720.

## Validation
Host C++ tests for RTCM CRC/framing and GSV/NAV-SAT/FIX time passed.
Mock syntax check of new dashboard code passed. Actual ESP32-P4 build and
screen/USB scheduling on the device are not verified in this environment
(no pioarduino SDK available). Settings UI, persistent settings, SD logging,
per-band signal analysis are NOT included yet.

# v0.5.0 AB Guidance

This project includes the corrected v0.4 dashboard color names and the same
USB/NTRIP configuration. In the dashboard, tap GUIDANCE at top right.
Manual visual guidance only; no steering actuator or vehicle control.
Operate touch controls only when stopped safely.

1. Obtain fresh RTK FIX, mount antenna securely and centered on tractor.
2. At the start point tap SET A. Travel a straight reference segment (20–50 m
   recommended), stop safely at B and tap SET B. Min AB 10 m, max 5 km.
3. Work width starts at the selected operation default (1.93 m initially); adjust to actual effective width using
   +/-0.05 or +/-0.50 m (0.50–20.00 m). Width changes release a locked line.
4. AUTO selects nearest line to the antenna. PASS 0 is AB, + is the right side
   of A->B and - the left (unchanged when viewing BA).
5. Tap AUTO -> LOCK on the desired pass if you want to prevent the automatic
   selection from jumping at the midpoint. Unlock with LOCK -> AUTO when
   moving to the next pass.
6. Direction is automatically determined from NAV-PVT heading of motion
   (see v0.6.4 below). D/DIR remains a manual flip. Direction is travel
   direction, NOT measured vehicle body heading when backing up.
   Error signs and schematic follow the selected travel direction.
   The dot is the GNSS antenna; LEDs show antenna side, not steering commands.
7. SAVE persists AB + width in ESP32 NVS. No automatic restore: use LOAD when
   returning to that field, verify coordinates and width. NEW AB and LOAD
   require two taps when replacing a current AB pair. NEW AB clears RAM only.
8. If RTK FIX is lost, data age reaches 1.5 s, or position is more than 5 km
   from A, the error and lightbar are suppressed. A/B capture is allowed only
   with fresh FIX. Display text refresh 5 Hz, actual GNSS update as received.

Projection: WGS84 ECEF coordinates (zero ellipsoid height) projected into
local east/north tangent plane at A. Cross-track = E*unitNorth - N*unitEast.
Nearest line number = round(cross-track / effective width).
Cross-track to selected line = cross-track - line number * effective width.
Reverse direction changes sign of error only. The calculation extends the
AB segment into an infinite straight line, not a field boundary/obstacle map.
This is antenna position guidance, not implement center; antenna offset, roll,
pitch, tractor slip, mounted implement offset and obstacle avoidance are not
compensated. Green center tolerance is +/-2 cm and is a display threshold,
not a guarantee of accuracy. Validate at low speed in an unobstructed field.
The 15-segment lightbar shows lateral error; after 2 cm deadband each step
represents 5 cm, with saturation at the ends.

Build environment remains C:/pio-tab5, pioarduino 54.03.21-2.
Copy the working local include/config.h from v0.4 (credentials not supplied).
Host AB geometry test, existing satellite/RTCM tests, UI compile/mock tests
(including NVS stub and loss of FIX) passed. Actual MCU compile, NVS behavior,
display timing, and field use are not verified here.

# v0.5.1 High Precision Guidance

The v0.5.0 description above applies except that AB guidance now exclusively
uses UBX-NAV-HPPOSLLH for position and UBX-NAV-PVT for valid fixed carrier
solution status, with matching iTOW. GGA and ordinary NAV-PVT position are
never the AB guidance coordinates; the original dashboard still supports them.

Configure the **native USB output** in u-center 2 Advanced configuration:
- CFG-RATE-MEAS = 200 (ms)
- CFG-RATE-NAV = 1
- CFG-MSGOUT-UBX_NAV_HPPOSLLH_USB = 1
- CFG-MSGOUT-UBX_NAV_PVT_USB = 1
Keep the existing RTCM3 input enabled. Output both messages each 200 ms.
No GNSS configuration is sent by this firmware.

Guidance accepts a matching high precision position + PVT fixed solution only.
HP invalidLlh, bad HP fragment, latest non-fixed PVT, mismatched iTOW without
a recent complete fixed pair, or data age >=600 ms pauses guidance. A previous
complete pair can be used briefly while the next pair arrives, never mixing
different iTOWs. GGA is never substituted. New iTOW is required to refresh
a pair; the last matched period dt is shown in ms (200 ms expected).
P, A, B use 9 decimal degree digits. AB offset is signed relative to A->B;
PASS offset is signed relative to selected AB/BA travel direction. H is
HPPOSLLH hAcc, not a guarantee. Coordinates are double precision.

IMPORTANT: re-register A and B. SAVE/LOAD now use NVS key linehp separate
from previous low-precision AB record (old record is not erased). Width
starts at the selected operation default unless an HP line is loaded. This prevents old AB truncation
affecting the comparison. Copy your working include/config.h locally.
The corrected ABGeometry.h (AB_PI macro collision fix) is included.

Reference: u-blox X20 HPG 2.10 interface description,
UBXDOC-304424225-21263 R02, sections 3.14.7 and NAV-PVT.

Host HP parser / matching / signed fragments / stale / non-FIX / rollover
/ millimeter displacement tests and mock guidance UI passed. AB geometry
(including artificial Arduino PI macro), RTCM and satellite regressions passed.
ESP32-P4 full compile and actual USB/field performance remain unverified.

# v0.5.2 Analog guidance meter

Replaces the horizontal lightbar with a large circular analog dial,
without changing AB geometry, HP/PVT synchronization, NVS storage, USB
or NTRIP. Negative (left of selected pass, in selected direction) is blue,
positive (right) is red. Center is zero; green needle, signed actual
distance in cm to 0.1 cm (m above 10 m). The display precision is not
a guarantee of GNSS accuracy. Full scale ±50 cm, 2 cm minor and 10 cm
major ticks. Beyond full scale the needle clips and OVER RANGE is shown
while the actual numeric distance remains visible. Within ±2 cm, ON LINE.
No needle without valid fresh matched RTK FIX and a usable AB line.

Meter redraws on changes at up to 5 Hz using a reusable RGB565 PSRAM sprite
(580 x 418 pixels), with direct draw fallback on allocation failure.
v0.5.1 saved HP AB lines remain compatible; tap LOAD after upload.
Copy your existing working v0.5.1 include/config.h locally, retain 5 Hz
X20P output settings, and use an ASCII-only path (e.g. F:/PIO/Tab5Guidance_v052).
Host tests for geometry, HP epochs, analog meter scale and invalid input,
RTCM and satellites passed. Guidance drawing mock passed. The actual
ESP32-P4 build, screen appearance and refresh performance remain unverified.

# v0.5.3 Fullscreen meter
Tap the central meter panel in normal guidance to expand the dial
from 406 px to approximately 678 px diameter. Tap anywhere in fullscreen
to return. Fullscreen displays work width, pass, direction, speed and
GNSS state/accuracy alongside the dial, without editable controls.
A tap to exit fullscreen never dispatches a hidden control. AB, width,
direction and lock state are preserved. A single meter sprite is
reallocated on mode transitions (700 x 700 RGB565 in fullscreen,
approximately 980 kB); direct drawing is the fallback if allocation fails.
Meter range, HP/PVT validity rules and maximum 5 Hz UI update are unchanged.
Fixed Arduino DEG_TO_RAD macro collision by using METER_DEG_TO_RAD.
All existing host tests passed with Arduino PI and DEG_TO_RAD macros
defined. Mock touch/render tests passed for both modes, cached redraw,
invalid fix, state retention and sprite allocation failure.
Actual ESP32-P4 firmware build and display timing remain unverified.

# v0.5.7 Touch keypad (historical)
Replaces the experimental USB numeric keyboard in v0.5.4–0.5.6.
The standard v0.5.3 USB host/CDC/NTRIP implementation and
C:/pio-tab5 Arduino-only environment are restored. No custom sdkconfig
or IDF rebuild. Connect EVK-X20P directly to Tab5 USB-A.
The X20P's internal USB hub still needs the original hub support.

A 3x3 touchscreen keypad is displayed in the right panel of both normal
guidance and expanded meter views. DEBUG/KEYPAD switches between the
normal keypad and the previous detailed coordinate view. Touch the
central dial or TAP TO RETURN to leave fullscreen; key taps do not exit.
One action per new touch (no automatic repeat).

7: register A; if A exists, tap again within 4 s to replace it and clear B.
8: register B; 10 m–5 km from A, only when not already registered.
9: shift all parallel lines so current pass deviation is zero.
4: restore original work width; 5: twice original width (max 20 m).
6: reverse displayed direction, equivalent to DIR.
1/2: shift all parallel lines left/right by half the current active width,
relative to the selected direction. 3: unassigned and inactive.
7/8/9 require fresh matched HP RTK FIX, and 9 requires AB.
1/2 require AB. Offset is right-positive in the fixed A->B frame.
Width changes release LOCK as before; offset changes retain LOCK.
SAVE stores A/B coordinates and original width only. Offset, double width,
direction and lock are temporary; NEW AB and LOAD reset offset.
Operate while safely stopped. No automatic steering.

Validation: seven native host logic tests and a mock UI test passed.
Run the mock on a PC with:
    g++ -std=c++17 -Iinclude -Itest/mock test/mock/host_guidance_ui.cpp -o ui_test
    ./ui_test
Actual ESP32-P4 firmware compilation, physical touchscreen and GNSS
operation are not verified in this environment.

# v0.5.8 Field controls and Day/Night modes

- Touch keypad: Aset / Bset / Zero, S / W / D, Rain / -H / SHP.
  S restores original width; W doubles original width; D reverses displayed
  direction; Rain opens the weather forecast;
  -H shifts left. SHP searches the field. Both normal and fullscreen.
- Fresh matching NAV-PVT + HPPOSLLH RTK FIX or FLOAT permits guidance
  (including LOCK). FLOAT is amber on the status and needle; FIX green.
  A/B registration and Zero remain FIX-only to avoid capturing a low-accuracy
  baseline/shift. Loss of RTK, invalid HP or stale data still pauses guidance.
  On FIX/FLOAT transition wait for the matching pair, never promote an old pair.
- Central deviation is rounded to nearest whole cm (always cm, no decimals).
  Geometry and needle retain full precision, so numeric 0 is not proof of
  exact position or centimeter accuracy, especially with FLOAT.
- WIDTH buttons change original width -10/-1/+1/+10 cm (W active width
  changes by twice that amount). Existing width clamp/lock behavior retained.
- Tap DayMode/NightMode to switch. Day = light panels/dial, brightness 255;
  Night = dark panels/dial and brightness 45 (on 0–255 scale).
  Toggle available in dashboard, normal guidance and fullscreen. The legacy
  diagnostic text screen remains black, but follows brightness.
  Default at reboot: DayMode. Theme change does not modify AB or width.
- No physical USB or Bluetooth keyboard support in this version. Same
  Arduino-only PlatformIO settings, copy local config.h as before.

Validation: seven host tests plus mock guidance UI passed; actual Tab5
firmware compilation, screen, brightness and GNSS operation unverified.


# v0.6.4 microSD field and AB-line loading (current)

Insert a FAT32 microSD card in the Tab5 built-in slot.
Connect the EVK-X20P directly to Tab5 USB-A after the USB host is ready.
The external hub and USB MSC client are no longer needed. X20P internal
USB hub support remains enabled in the existing Arduino SDK.

Required on microSD:
  /SHP/fields_AB.shp
  /SHP/fields_AB.dbf
Optional companion files:
  /SHP/fields_AB.shx (not used; sequential scan)
  /SHP/fields_AB.epsg (optional, 4326 / 4612 / 6668 geographic only)

Tap SHP in the guidance view or fullscreen with a current RTK FIX/FLOAT
position. Search uses the antenna coordinates at the tap. Polygon type 5,
multipart, holes and boundary points are supported. The supplied SHP has
geographic longitude/latitude coordinates in degrees (x=longitude,
y=latitude), so no plane rectangular projection is used. Without CRS
metadata, geographic coordinates are assumed GNSS-compatible; actual
datum is not confirmed, and no datum/epoch correction is performed.

The UTF-8 DBF supplies CHIBANN (field name), CHISEKI (area in square
meters), ALAT/ALON and BLAT/BLON (decimal geographic degrees). On a unique
match with valid A/B coordinates and AB length 10 m to 5 km, replace the
active AB line, preserving base and effective widths (including x2).
Set SHIFT to 15 cm outward (+right / -left relative to A->B), lock=AUTO
and reset the direction tracker (initial A->B, then automatic). The original A/B coordinates are unchanged. Determine
the exterior from SHP polygon area on both sides of the AB line in the
same local metre-based frame as the guidance engine. Each ring must have
at least 80% of its area on the same interior side; if the side cannot be
determined, keep the previous AB line and display a warning. This is a
15 cm translation relative to the stored straight AB line, not a 15 cm
buffer around every point of the irregular polygon. Repeated SHP presses
reset the shift to 15 cm rather than accumulating. Manual A/B registration
does not receive this shift. No automatic NVS SAVE; the existing SAVE
stores original A/B coordinates and width, not the runtime SHIFT. Reload
via SHP to restore the automatic 15 cm shift.
Close the popup to return to the meter. If no match, invalid/missing AB,
multiple matches, missing/corrupt files or SD error, retain the previous
AB line. Multiple matches show first nondeleted field and count, no AB load.
Closing while a query is pending cancels application of that result.
Manually registering A/B and Zero still requires FIX.

No data from supplied fields is embedded in firmware. SD files are opened
read-only; no automatic formatting or changes to the data. Verify the selected field and AB direction while stopped;
FLOAT and uncertain geodetic datum may misidentify fields near boundaries.
Not a legal cadastral positioning tool.

SD: native ESP-IDF SDMMC slot 0 (not SPI), following M5Stack Tab5 BSP:
CLK=43, CMD=44, D0=39, D1=40, D2=41, D3=42, on-chip IO LDO channel 4.
First attempt: 4-bit, 20 MHz. If SD initialization fails, retry 1-bit at
5 MHz. ESP_FAIL (FAT mount failure per IDF API) is reported separately.
Use esp_vfs_fat_sdmmc_mount and read-only stdio files, then unmount.
SD card power-control handle is retained across attempts.
Serial logs show LDO result, SDMMC width/frequency, ESP-IDF error name
and code, and card information on success. A failed unmount requires restart.
No format-on-failure, no SD file write. FAT32 recommended; exFAT not tested.
No card required at boot. Insert/reinsert when idle, then press SHP to retry.
No extra SDK installation; use the previous pioarduino 54.03.21-2.
Reference: M5Tab5-UserDemo/platforms/tab5/components/m5stack_tab5/m5stack_tab5.c.
The USB MSC/BOT and SPI SD driver are not used.
Independent FreeRTOS worker; SD reads are not in the GNSS/UI loop.

Host validation: 257 DBF records, including 254 polygon and 3 null shape
records. All 254 polygon interior samples matched their own record.
185 polygon records have AB lines accepted by the existing geometry;
184 have a clear exterior and receive the shift, 1 is ambiguous.
69 have unavailable/invalid coordinates or invalid AB length. UTF-8,
hole/boundary/deletion, mock UI AB replacement and preservation,
mock native SDMMC LDO, 4-bit/1-bit retry, FAT mount error, VFS read-only search, remount, missing files and unmount errors passed.

Build field test: g++ -std=c++17 -Iinclude test/host_fields.cpp -o field_test
Optional real regression: ./field_test path/to/SHP
SD host test: g++ -std=c++17 -Iinclude -Itest/mock_sd test/mock_sd/host_sd_fields.cpp -o sd_test
Run ./sd_test temporary_card_root latitude longitude (use a temporary copy
of the SHP folder; the test creates and removes an EPSG file).
Actual ESP32-P4 Arduino firmware build and simultaneous USB GNSS/microSD
on hardware are not verified here.


# v0.6.4 Automatic travel-direction switching (current)
Use the RTK FIX or FLOAT matched NAV-PVT/HPPOSLLH epoch; parse NAV-PVT
gSpeed, headMot, and headAcc. An observation is accepted at speed >=1 km/h,
heading accuracy estimate >0 and <=30 degrees, and within 45 degrees of
either A->B or B->A. Three consecutive distinct iTOW epochs of the opposite
direction are required (normally 0.4 seconds from first to third at 5 Hz).
Intermediate turn angles, stopped/slow motion, poor accuracy, and stale data
retain the previous indicated direction; interrupted evidence is discarded.
An iTOW gap >1000 ms resets the pending evidence. Repeated UI draws cannot
count as new observations. Initial direction is A->B pending observation.
D and the existing DIR control immediately flip left/right; if this disagrees
with the last confirmed automatic direction, MAN persists until the next
confirmed physical reversal (or first reliable direction if unknown).
A second manual flip back to the last confirmed direction resumes AUTO.
New A/B, LOAD, and successful SHP load reset the direction tracker.
Direction status in normal/fullscreen: WAIT (not acquired), AUTO, MAN.
The pass LOCK/AUTO selection is separate. Direction switching only changes
displayed sign and left/right pass numbering; width, lock, AB coordinates,
and SHIFT (including SHP 15 cm shift) remain unchanged.
Single-antenna course is movement direction, not tractor body heading;
when reversing/backing up or turning, use discretion. Not auto steering.
Host tests cover course accuracy decode, turn, stopped/poor heading, duplicate
epochs, manual flip/resume, GPS-week rollover, normal/fullscreen mock UI,
RTK FLOAT, and preservation of shifted geometry. Hardware build/test not done.
