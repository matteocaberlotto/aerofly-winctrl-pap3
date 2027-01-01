# Aerofly FS 4 / WinCtrl PAP3

Experimental Windows x64 external DLL for the WinCtrl PAP3 MCP (USB 4098:BF0F).

**0.10.0-alpha3**: Baron B58 HDG SEL uses the SDK Event qualifier
validated on C172, after hardware testing reported the virtual button
moving without mode activation. The alpha2 V/S Event fix was confirmed
working. King Air C90 GTX and all other profiles are unchanged;
Extra 330 has no AP/MCP to bind.

| Aircraft | SDK aircraft ID | Status |
|---|---|---|
| 737 MAX 9 | `b737_max9` | Tested (partial mode LEDs) |
| 737-800 NG | `b737_800` | Tested |
| 737-900 NG | `b737_900` | Tested |
| 737 Classic | `b737` | Tested |
| A319 | `a319` | Tested |
| A320 | `a320` | Tested |
| A320neo | `a320_neo` | Tested |
| A321 | `a321` | Tested |
| A321XLR | `a321_xlr` | Tested |
| A330-300 | `a330_300` | Tested |
| A350-1000 | `a350_1000` | Tested |
| A380 | `a380` | Tested |
| 777-300ER | `b777_300er` | Tested |
| 777F | `b777f` | Tested |
| 787 | `b787` | Tested |
| 787-9 | `b787_9` | Tested |
| 747 | `b747` | Tested |
| CRJ-900 | `crj900` | Alpha (testing deferred) |
| Cessna 172 | `c172` | Tested |
| Baron B58 | `b58` | Alpha |
| King Air C90 GTX | `c90gtx` | Tested |
| Extra 330 | `extra330` | Not applicable (no AP/MCP) |

## Baron B58 / King Air C90 GTX acceptance test (0.10.0)

Both have a single AP and no autothrottle. Both use the external SDK
Master and Disengage Event bindings validated on the C172. Individual
FD, yaw damper and coupling LED feedback is not independently exposed.

| PAP3 | Baron B58 | King Air C90 GTX |
|---|---|---|
| ALT rotary | Autopilot.SelectedAltitude (Step +/−) | Same |
| HDG rotary | Autopilot.SelectedHeading (Step inverted) | Same |
| IAS rotary | Disabled (blank window) | Autopilot.SelectedSpeed (Step +/−) |
| V/S rotary | Autopilot.Vertical (Step +/−) | Autopilot.SelectedChange (Step inverted, based on CRJ wheel) |
| CRS L rotary | Navigation.SelectedCourse1 (Step inverted) | Navigation.SelectedCoursePilot (Step inverted) |
| CRS R rotary | Navigation.SelectedCourse2 (Step inverted) | Navigation.SelectedCourseCopilot (Step inverted) |
| CMD A | Autopilot.Master (Event) | Same |
| DISENGAGE | Autopilot.Disengage (Event) | Same |
| HDG SEL | Autopilot.Heading (Event) | Autopilot.Heading (Toggle) |
| LNAV / VOR LOC | Autopilot.Navigation (Toggle) | Same |
| APP | Autopilot.Approach (Toggle) | Same |
| ALT HOLD | Autopilot.AltitudeHold (Toggle) | Same |
| V/S | Autopilot.VerticalSpeed (Event) | Autopilot.VerticalSpeed (Toggle) |
| LVL CHG | Autopilot.ARM (Toggle) | Autopilot.FlightLevelChange (Toggle) |
| SPEED | Unbound | Autopilot.FlightLevelChange (Toggle) |
| VNAV | Unbound | Autopilot.VerticalNavigation (Toggle) |
| CWS A | Autopilot.YawDamper (Toggle) | Autopilot.NavigationSourceTransfer (Toggle) |
| CWS B | Autopilot.REV (Toggle) | Autopilot.YawDamper (Toggle) |
| ALT INTV | Autopilot.ARM (Toggle) | Autopilot.AltitudeArm (Toggle) |
| C/O | Unbound | Autopilot.UseMachNumber (Toggle) |
| FD L | Autopilot.FlightDirector (Toggle) | Autopilot.FlightDirector0 (Event) |
| FD R | Unbound | Autopilot.FlightDirector1 (Event) |

The two FD styles are operated on physical switch transitions, so
align initial switch positions with the virtual cockpit. NAV follows the
selected navigation source. The B58 shares the C172 display/LED policy:
LVL CHG indicates altitude arming, not speed-based climb. On the C90 GTX,
SPEED and LVL CHG indicate FLC pitch mode with candidate mode aliases;
VNAV is distinct. The Mach numeric window is unavailable when Mach mode
is indicated; the speed rotary remains enabled. N1, CMD B, SPD INTV,
A/T and the bank selector are left unbound; no fabricated state is
reported for them.

On B58 alpha2 hardware testing confirmed V/S mode activation and UP/DN
rotary response after the Event qualifier change. Alpha3 applies the
same change to HDG SEL only; verify HDG mode activation and its existing
telemetry-driven LED. King Air was reported working in alpha1; its
bindings remain unchanged.

Test both OBS encoders and verify independent generic SDK course readback.
The C90 GTX uses native pilot/copilot Step bindings; as with the CRJ,
these may not be reflected in the generic course telemetry. Confirm the
V/S wheel polarity on both aircraft and record any unexpected modes
from the simulator log rather than latching LEDs locally.

The Extra 330 has actual flight instrumentation but no selected AP
targets or AP mode controls in the supplied inventory. It deliberately
remains unsupported: all MCP numeric windows/mode LEDs clear and no
commands are sent when it is loaded.

## Cessna 172 classic-panel acceptance test (0.9.0)

The C172 has a single AP with altitude preselect and UP/DN buttons.
The IAS window is deliberately blank and its encoder is disabled:
the surveyed autopilot has no selected-speed control.

| PAP3 | C172 action | SDK message | Qualifier |
|---|---|---|---|
| ALT rotary | Altitude preselect | Autopilot.SelectedAltitude | Step |
| HDG rotary | Heading bug | Autopilot.SelectedHeading | Step inverted |
| V/S rotary | UP/DN | Autopilot.Vertical | Step (+1 UP / -1 DN) |
| CRS L rotary | NAV1 OBS | Navigation.SelectedCourse1 | Step inverted |
| CRS R rotary | NAV2 OBS | Navigation.SelectedCourse2 | Step inverted |
| LVL CHG / ALT INTV | ARM (altitude preselect) | Autopilot.ARM | Event |
| HDG SEL | HDG | Autopilot.Heading | Event |
| LNAV / VOR LOC | NAV | Autopilot.Navigation | Event |
| APP | APR | Autopilot.Approach | Event |
| ALT HOLD | ALT | Autopilot.AltitudeHold | Event |
| V/S | VS | Autopilot.VerticalSpeed | Event |
| CMD A | AP | Autopilot.Master | Event |
| CWS B | REV (back course) | Autopilot.REV | Event |
| DISENGAGE | AP off | Autopilot.Disengage | Event |

Other controls (including SPEED, A/T, FD, CMD B, CWS A, C/O and the
bank selector) are deliberately unbound. NAV follows the simulator's
chosen navigation source. LVL CHG indicates altitude arming, not
speed-based climb. CMD A reflects the SDK's aggregate AP engagement;
the other mode LEDs use candidate SDK aliases pending a runtime trace.
Alpha1 used the native control inventory Toggle qualifier for Master;
alpha2 instead uses the external SDK Event qualifier. The disconnect
bar sends the documented explicit disengage Event regardless of the
reported AP state, rather than a guarded Master toggle. Runtime
testing confirmed the alpha2 correction.

Check ALT/HDG/VS and both OBS knobs in both directions. The three
autopilot numeric senders were identified; course readback via the
generic SDK messages has not yet been confirmed, so OBS commands
remain enabled even if one or both CRS windows are blank. Verify
the two OBS knobs independently. Press CMD A, HDG SEL, ALT HOLD,
LVL CHG, V/S, VOR LOC, APP, CWS B and DISENGAGE and check telemetry
and corresponding lamps. The V/S encoder follows native UP/DN
behavior, which can depend on the active AP mode.

## CRJ-900 FGCP acceptance test (0.8.0)

This aircraft has a single AP and no autothrottle. SPEED is a vertical
pitch mode. NAV follows the selected navigation source. The V/S encoder
drives the native pitch wheel and therefore follows the active vertical
mode (it may change speed in SPEED mode rather than V/S). The SDK's
selected numeric values are displayed as received.

| PAP3 | CRJ action | SDK message | Qualifier |
|---|---|---|---|
| ALT rotary | Altitude selector | Autopilot.SelectedAltitude | Step |
| HDG rotary | Heading selector | Autopilot.SelectedHeading | Step inverted |
| IAS rotary | Speed selector | Autopilot.SelectedSpeed | Step |
| V/S rotary | Pitch wheel | Autopilot.SelectedChange | Step inverted |
| CRS L rotary | Pilot course (experimental) | Navigation.SelectedCourse1 | Absolute radians |
| CRS R rotary | Copilot course (experimental) | Navigation.SelectedCourse2 | Absolute radians |
| SPEED / LVL CHG | SPEED | Autopilot.FlightLevelChange | Toggle |
| HDG SEL | HDG | Autopilot.Heading | Toggle |
| LNAV / VOR LOC | NAV | Autopilot.Navigation | Toggle |
| APP | APPR | Autopilot.Approach | Toggle |
| ALT HOLD | ALT | Autopilot.AltitudeHold | Toggle |
| V/S | VS | Autopilot.VerticalSpeed | Toggle |
| CMD A | AP | Autopilot.Master | Toggle |
| CWS A | CPL | Autopilot.NavigationSourceTransfer | Toggle |
| CWS B | BC | Autopilot.BackCourse | Toggle |
| C/O | IAS/MACH | Autopilot.UseMachNumber | Toggle |
| ALT INTV | Cancel altitude alert | Autopilot.CancelAltitudeAlert | Event |
| FD L/R | FD1/FD2 | Autopilot.FlightDirector0/1 | Event |
| DISENGAGE | AP disconnect | Autopilot.Disengage | Event |

N1, VNAV, CMD B, SPD INTV and A/T ARM are deliberately unbound. The
physical bank selector is unbound (the virtual BANK control is a toggle).
FDs are event-operated on physical switch transitions, so align the
initial positions in the virtual cockpit. No independent FD or CPL
LED feedback has been confirmed. SPEED/LVL CHG share a mode indication;
NAV/VOR LOC lamps distinguish observed navigation modes when possible.
The alpha1 runtime trace confirmed SPEED toggling between CLB and ATT,
and the pitch wheel decreasing V/S for physical UP. Alpha2 reverses
that polarity and recognizes CLB/DES as SPEED and ALT_CRZ as altitude hold.
Neither native pilot/copilot course Step command changed the generic SDK
course readbacks (both reached 089 and then stayed there). Alpha2 tests
absolute writes to the documented SDK course messages instead; independent
CRS operation is not yet verified. Numeric Mach remains unverified.
The A/T input was unmapped and SDK throttle feedback stayed disengaged,
so no A/T lamp or command is added.

## 747 MCP acceptance test (0.7.0)

The 747 uses the same primary widebody commands and signed relative encoders
as the 777/787 except for the three separate autopilot channel buttons.

| PAP3 | 747 action | SDK message | Qualifier |
|---|---|---|---|
| CMD A | AP L | Autopilot.Master0 | Event 1 |
| CMD B | AP R | Autopilot.Master2 | Event 1 |
| CWS B | AP C | Autopilot.Master1 | Event 1 |
| CWS A | HDG HOLD | Autopilot.HeadingHold | Event 1 |

All other common bindings follow the 777/787 table below. The 747 lacks the
V/S-FPA and HDG/TRK toggles. V/S uses the corrected physical UP/DOWN polarity
from 0.6.0-alpha2 (+1/-1); verify this and all displays against the virtual MCP.
The single 747 A/T switch uses the observed aggregate A/T state. As on
other Boeing profiles, the CMD A LED indicates aggregate AP engagement;
CMD B and CWS B cannot represent independent AP channel states. Numeric Mach
and bank limit remain deferred; CRS requires actual SDK course readback.

## 777 / 787 MCP acceptance test (0.6.0)

The two 777 inventories match each other for AP/course controls, senders
and AP input message/type mappings; the two 787 inventories also match.
The relevant MCP actions below are identical across all four.

- Check ALT, HDG, IAS, V/S rotary directions and SDK display readback.
  The four primary encoders send individual Step messages. Clockwise
  sends +1 for ALT and SPD, -1 for HDG. Hardware validation in alpha1
  found V/S reversed; alpha2 sends +1 for physical V/S UP, -1 for DOWN.
  Airbus and 737 encoder behavior is unchanged.
- The simulator controls its own altitude increment and IAS/Mach/FPA
  step sizes. Numeric Mach/FPA are not available in the documented
  per-field SDK messages; Mach blanks the IAS window but the speed
  rotary remains enabled. IAS/HDG/VS show SDK numeric selected values
  without exact window visibility or FPA rendering.
- CRS L/R use SDK course messages only when actual values arrive;
  no widebody MCP course controls were identified in the inventories.
- CMD A/B use the same Master Event with values 1 and 2, respectively.
  The CMD A LED is still aggregate AP engagement, not a channel state.
- The two virtual A/T arm switches share one Step message, operated by
  the PAP3 spring-return A/T switch using the observed aggregate state.
- CWS A selects HDG HOLD and CWS B toggles V/S/FPA (there are no separate
  CWS controls). Their LEDs use active HDG/TRK HOLD and FPA modes,
  not a fabricated switch state.
- HDG SEL and FD L/R remain separate controls. SPD INTV and ALT INTV
  retain their confirmed Toggle and Event qualifiers. Dedicated
  787 speed/heading/altitude transfer and bank limit are not mapped.
- LED mode-name aliases, including TRK SEL, FLCH SPD, THR REF and FPA,
  require simulator confirmation. CMD B and FD independent feedback
  remain deferred.

| PAP3 | SDK message | Qualifier / value |
|---|---|---|
| ALT rotary | Autopilot.SelectedAltitude | Step +/-1 |
| HDG rotary | Autopilot.SelectedHeading | Step inverted |
| IAS rotary | Autopilot.SelectedSpeed | Step +/-1 |
| V/S rotary | Autopilot.SelectedVerticalSpeed | Step +1 UP / -1 DOWN |
| N1 | Autopilot.Thrust | Event |
| SPEED | Autopilot.Speed | Event |
| VNAV | Autopilot.VerticalNavigation | Toggle |
| LVL CHG | Autopilot.FlightLevelChange | Event |
| HDG SEL | Autopilot.Heading | Event |
| LNAV | Autopilot.ManagedHeading | Toggle |
| VOR LOC | Autopilot.Localizer | Toggle |
| APP | Autopilot.Approach | Toggle |
| ALT HOLD | Autopilot.AltitudeHold | Event |
| V/S | Autopilot.VerticalSpeed | Event |
| CMD A | Autopilot.Master | Event 1 |
| CMD B | Autopilot.Master | Event 2 |
| CWS A | Autopilot.HeadingHold | Event |
| CWS B | Autopilot.UseFlightPathAngle | Toggle |
| C/O | Autopilot.UseMachNumber | Toggle |
| SPD INTV | Autopilot.SpeedIntervention | Toggle |
| ALT INTV | Autopilot.AltitudeIntervention | Event |
| FD L/R | Autopilot.FlightDirector0/1 | Step |
| A/T ARM | Autopilot.ThrottleArm | Step |
| DISENGAGE | Autopilot.Disengage | Event |

## Airbus FCU acceptance test (0.5.0)

The eight aircraft share primary FCU control identifiers. A319/A320/A320neo/A321/A321XLR
use identical AP control metadata. The XLR inventory also matches the A321
sender and AP input mappings. A330 has a native ALT HOLD event; A350/A380
add a common FD toggle and use Toggle instead of Event for AP1/AP2/A/THR.
The implementation uses only exact inventory identifiers for each profile.

- Check ALT, HDG, IAS and V/S knob directions and display readback.
  The four primary encoders send the actual FCU Step messages, one per
  detent; the simulator selects step sizes (including 100/1000 ft and
  Mach). Heading clockwise sends Step -1, the other three Step +1.
- The IAS display shows three dashes when the documented SDK
  SpeedManaged flag is active, even in Mach mode; selected numeric Mach
  is not exposed and is blank, but the relative speed knob remains active.
- HDG/VS show SDK numeric selected values, not the exact FCU managed/preview
  window visibility, nor a numeric FPA display. CRS L/R use the existing
  generic SDK course interface only if a real course value is received;
  Airbus course control via that interface is unverified.
- Try N1/SPEED, HDG SEL/LNAV, LVL CHG/VNAV/ALT HOLD, V/S, LOC/APPR,
  CMD A/B, disconnect, C/O and the spring-return A/T switch.
- FD controls are toggle-only in the aircraft inventory. Match the physical
  maintained FD position and virtual state before testing; transitions toggle
  the virtual FD, not an absolute on/off state. A350/A380 expose only a common
  FD command, routed to the left switch; the right switch is unbound.
- CWS A selects HDG/TRK mode; CWS B requests V/S zero only on A319/A320/neo/A321/XLR
  and A330. Bank angle and SPD/ALT INTV remain unbound on Airbus.
- LEDs use read-only SDK mode strings and flags. N1 indicates managed speed,
  SPEED selected speed, CMD A aggregate AP engagement. AP2, CWS and FD feedback
  are not independently available. Airbus mode aliases require hardware testing.
- Send logs if any control or lamp fails; check aircraft/profile detection and
  `STEP TX`, `MCP TX`, `AP ...`, and `Vertical mode:` entries.

### Airbus bindings

| PAP3 | FCU action | SDK message | Qualifier |
|---|---|---|---|
| ALT rotary | ALT change | Autopilot.SelectedAltitude | Step |
| HDG rotary | HDG change | Autopilot.SelectedHeading | Step (reversed) |
| IAS rotary | SPD/MACH change | Autopilot.SelectedSpeed | Step |
| V/S rotary | V/S change | Autopilot.SelectedVerticalSpeed | Step |
| N1 | SPD push | Autopilot.ManagedSpeed | Event |
| SPEED | SPD pull | Autopilot.Speed | Event |
| VNAV | ALT push | Autopilot.ManagedAltitude | Event |
| LVL CHG | ALT pull | Autopilot.Altitude | Event |
| HDG SEL | HDG pull | Autopilot.Heading | Event |
| LNAV | HDG push | Autopilot.ManagedHeading | Event |
| VOR LOC | LOC | Autopilot.Localizer | Toggle |
| APP | APPR | Autopilot.Approach | Toggle |
| ALT HOLD | ALT push (A319/A320/neo/A321/XLR) | Autopilot.ManagedAltitude | Event |
| ALT HOLD | Native ALT HOLD (A330/A350/A380) | Autopilot.AltitudeHold | Event |
| V/S | V/S pull | Autopilot.VerticalSpeed | Event |
| CMD A/B | AP1/AP2 | Autopilot.Master0/1 | Event or Toggle (A350/A380) |
| CWS A | HDG/TRK | Autopilot.UseTrackFlightPathAngle | Toggle |
| CWS B | V/S push (except A350/A380) | Autopilot.SelectedVerticalSpeedZero | Event |
| C/O | SPD/MACH | Autopilot.UseMachNumber | Toggle |
| FD L/R | FD1/FD2 (except A350/A380) | Autopilot.FlightDirector0/1 | Toggle |
| FD L | Common FD (A350/A380) | Autopilot.FlightDirector | Toggle |
| A/T ARM | A/THR | Autopilot.ThrottleArm | Event or Toggle (A350/A380) |
| DISENGAGE | AP disconnect | Autopilot.Disengage | Event |

The SDK supplies four common selected numeric values; the shared unit conversion
from Boeing is reused while relative Step replaces absolute target writes on the
four Airbus FCU knobs. No additional commercial aircraft assets are included.

## 737 NG acceptance test

Test each NG using the same procedures as the MAX 9 below. Verify the log
shows `MCP profile: 737-800 NG` or `MCP profile: 737-900 NG`. The control
inventory confirms equivalent command metadata, not necessarily every
runtime FMA string or simulator lamp state. The LED mapping therefore
requires on-hardware confirmation. The existing aggregate CMD A indicator
and deferred Mach, bank angle, individual CMD B/CWS/FD feedback are unchanged.

## 737 Classic alpha test

The common bindings and LED mode mappings are reused, with these differences:

- N1 maps to the Classic EPR button; VNAV maps to its FMS button.
- CMD A/B send `Autopilot.Master0/1` with Step +1 instead of Toggle.
  Test engagement on each channel; use DISENGAGE to release the AP.
- DISENGAGE uses the SDK event confirmed by the Classic input-event inventory.
- Separate CWS A/B, SPD INTV and ALT INTV commands are not exposed in the
  Classic inventory, so those physical buttons are intentionally unbound.
- Mode feedback is read from the simulator; CMD A remains an aggregate AP
  indicator (not independent channel feedback). Classic mode aliases and
  FD/A/T switch behavior still need real simulator testing.
- Send the log after checking six displays/knobs, MCP clicks, lamps and
  switching back to the MAX 9. The log shows `MCP profile: 737 Classic`
  or `MCP profile: 737 MAX 9` on aircraft change.
- Mach numeric selection and bank angle remain deferred on all profiles.

## NG / MAX MCP acceptance test

The NG and MAX 9 TMD inventories identify identical simulator control messages and
qualifiers. The first HID report seeds switches without sending commands.
Commands are emitted on rising edges, or both edges for the flight directors.
Switch polarity follows our FlightGear PAP3 profile; verify on hardware.

- Test on the NG or MAX 9 with the aircraft powered and appropriate AP conditions.
- Observe each click in the virtual cockpit, then its corresponding indicator
  on the PAP3. Also operate the virtual MCP directly to test feedback.
- Test FD L/R in both directions, standard spring-return A/T ARM, and
  DISENGAGE bar down/up. Only the down edge sends a disconnect event.
- Test N1, SPEED, VNAV, LVL CHG, HDG SEL, LNAV, VOR LOC, APP, ALT HOLD,
  V/S, CMD A/B, CWS A/B, C/O, SPD INTV and ALT INTV as flight conditions permit.
  VNAV/SPD INTV/ALT INTV raw indices are provisional until hardware test.
- A/T uses the last known simulator A/T mode to choose a signed step, ignoring
  spring-back. Unknown A/T state is logged and does not send a command.
- Mode LEDs are derived from SDK mode strings, not physical button presses.
  Only HDG, VS, SPD and ARM were observed in the initial simulator log; other
  string aliases are provisional. CMD A now displays the SDK's aggregate
  `Autopilot.Engaged` flag as a provisional AP indicator. It does not distinguish
  CMD A, CMD B or CWS engagement. CMD B, CWS A/B and FD LEDs remain off until
  independent simulator feedback is verified.
- The V/S window remains as in 0.2.0. C/O can request Mach but numeric Mach
  selection/display is not yet implemented. Bank angle remains unbound.
- Return the log and note any hardware/virtual cockpit disagreement. New log
  records include HID raw button, emitted command, SDK mode changes and LED mask.

## Build (WSL / Ubuntu)

From the repository root:

```sh
make test
make
```

For a new environment only, run `make setup` first. The first build downloads
HIDAPI 0.14.0 via CMake if no compatible package is already installed.
Output: `build/win/winctrl-pap3.dll`.

Alternatively, use Visual Studio 2022 and CMake in a Windows developer terminal:

```powershell
cmake -S . -B build/native -G "Visual Studio 17 2022" -A x64
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
```

Output: `build/native/Release/winctrl-pap3.dll`.

## Installation

1. Close Aerofly FS 4 and SimAppPro, and any other software controlling the PAP3.
2. Replace the DLL in the actual Windows Documents folder:
   `Documents/Aerofly FS 4/external_dll/` (create the subfolder if needed).
   Do not copy it to the Steam aircraft installation directory.
3. Disable native Aerofly joystick bindings for the PAP3 inputs to prevent duplicate commands.
4. Plug in PAP3 and start Aerofly FS 4. Load a Boeing 737 with its MCP powered.
5. The log is written beside the DLL as `winctrl-pap3.log`.
6. To uninstall, close the simulator and remove the DLL.

Example WSL deployment (adjust username and Documents path; OneDrive redirection may differ):

```sh
make deploy AEROFLY_DIR="/mnt/c/Users/YOUR_USER/Documents/Aerofly FS 4"
```

Manual copy from WSL:

```sh
explorer.exe "$(wslpath -w "$PWD/build/win")"
```

## LCD regression test (737 family)

1. Verify ALT is still bidirectional, 100 ft each direction.
2. For each of HDG, IAS, V/S and CRS L/R, rotate the virtual knob first, then the
   physical knob in both directions. Check both LCDs match.
3. Test HDG and course wrap at 359/000. Test V/S positive and negative values
   with the V/S mode selected in the simulator.
4. In IAS mode, one detent changes speed by 1 kt. In Mach mode the IAS window
   is intentionally blank and its knob disabled (Mach support is deferred).
5. Confirm the six displays agree after changing multiple knobs quickly.
6. Close the simulator; the LCD should clear.

If a feature fails, report individual direction and feedback and send the log.
The existing ALT 12345 two-second local self-test and diagnostic log are retained.

## Boeing binding specification

| Field | SDK message | SDK unit | MCP unit / detent | Raw HID down / up |
|---|---|---|---|---|
| ALT | Autopilot.SelectedAltitude | m | ft / 100 | 23 / 24 |
| HDG | Autopilot.SelectedHeading | rad | deg / 1 | 21 / 22 |
| IAS | Autopilot.SelectedAirspeed | m/s | kt / 1 | 19 / 20 |
| V/S | Autopilot.SelectedVerticalSpeed | m/s | ft/min / 100 | 38 / 39 |
| CRS L | Navigation.SelectedCourse1 | rad | deg / 1 | 17 / 18 |
| CRS R | Navigation.SelectedCourse2 | rad | deg / 1 | 25 / 26 |

All six are Double / Value / ReadWrite in the official SDK sample.
Aircraft name via `Aircraft.Name`. Read-only Mach state via
`Autopilot.UseMachNumber`; V/S mode name via `Autopilot.ActiveVerticalMode`
is logged for future visibility logic.

- Heading/course convert between Aerofly east-zero counterclockwise radians and
  MCP north-zero clockwise degrees (90° minus raw angle, modulo 360). Temporary limits: ALT 0–50,000 ft, IAS
  0–999 kt, V/S ±9,900 ft/min. Simulator readback is authoritative.
- New field values are shown whenever a valid SDK value has been received,
  except IAS in Mach mode. V/S display is not yet conditional on active mode.
- MAX 9 MCP controls are retained; Classic controls and mode LEDs are experimental.
- Rotary/LCD detection uses the existing 737 substring match in Aircraft.Name.
  Button/LED profiles use exact aircraft identifiers from inventories.
- Separate pending values per field absorb rapid rotations; no optimistic
  display values; the display uses the last received simulator state.
- Portable tests cover all six encoder inputs, unit round-trips, signed V/S
  display, wraparound and SDK serialization.

## NG / MAX MCP bindings

All outgoing button messages use Double / ReadWrite / None (unit).
The Classic exceptions are documented above.
Qualifiers match the aircraft inventory. Values are 1 for momentary commands
and +/-1 for switch steps. Raw indices are zero-based.

| Control | Raw HID | SDK message | Qualifier |
|---|---:|---|---|
| N1 | 0 | Autopilot.Thrust | Toggle |
| SPEED | 1 | Autopilot.Speed | Toggle |
| VNAV | 2 | Autopilot.VerticalNavigation | Toggle |
| LVL CHG | 3 | Autopilot.FlightLevelChange | Toggle |
| HDG SEL | 4 | Autopilot.Heading | Toggle |
| LNAV | 5 | Autopilot.ManagedHeading | Toggle |
| VOR LOC | 6 | Autopilot.Localizer | Toggle |
| APP | 7 | Autopilot.Approach | Toggle |
| ALT HOLD | 8 | Autopilot.AltitudeHold | Toggle |
| V/S | 9 | Autopilot.VerticalSpeed | Toggle |
| CMD A | 10 | Autopilot.Master0 | Toggle |
| CWS A | 11 | Autopilot.ControlWheelSteering0 | Toggle |
| CMD B | 12 | Autopilot.Master1 | Toggle |
| CWS B | 13 | Autopilot.ControlWheelSteering1 | Toggle |
| C/O | 14 | Autopilot.UseMachNumber | Toggle |
| SPD INTV | 15 | Autopilot.SpeedIntervention | Toggle |
| ALT INTV | 16 | Autopilot.AltitudeIntervention | Event |
| FD L/R | 27/29 | Autopilot.FlightDirector0/1 | Step |
| DISENGAGE | 32 | Autopilot.Disengage | Event |
| A/T ARM | 40 | Autopilot.ThrottleArm | Step |

The inventory utility from preflight is retained:
`python3 scripts/tmd_inventory.py "/path/to/aircraft/b737_max9" -o inventory.json`.
It produces identifiers and metadata only, not complete aircraft files.

## Sources and licenses

Project code: MIT (see LICENSE).
The official header in `third_party/ipacs/tm_external_message.h` is unmodified and
retains its own copyright and redistribution conditions; see also
`third_party/ipacs/NOTICE.txt`. It is not relicensed MIT. The sample CPP is not included.
HIDAPI is separately licensed; when redistributing a built DLL, retain the applicable
HIDAPI license and the IPACS notice in the distribution.

- Official SDK: https://www.aerofly.com/developer/
- Existing PAP3 integrations:
  https://github.com/matteocaberlotto/flightgear-winctrl-pap3
  https://github.com/matteocaberlotto/winctrl-xplane-plugin
