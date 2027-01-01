# Aerofly FS 4 / WinCtrl PAP3

Experimental Windows x64 external DLL for the WinCtrl PAP3 MCP (USB 4098:BF0F).

**0.3.0-preflight**: Boeing 737 family, all six rotary selections and their LCD
windows (ALT, HDG, IAS, V/S, CRS left/right). ALT, IAS and V/S were validated on hardware; HDG/CRS inputs and feedback
worked in alpha1 but reported a shifted angle. Alpha2 corrects the conversion.

## 0.3.0 preflight: collect actual MCP bindings

No new physical buttons or LEDs are enabled yet. This build retains the validated
0.2.0 behavior and logs SDK AP mode names and flags when they change. It also
provides a read-only TMD metadata inventory, for determining the exact messages
and qualifiers used by the target aircraft.

Use Steam > Manage > Browse local files, then identify the Boeing 737-800 NG
aircraft directory under `aircraft`. The current aircraft short name appears
in the plugin log. From WSL, run:

```sh
python3 scripts/tmd_inventory.py "/mnt/c/PATH/TO/Aerofly FS 4 Flight Simulator/aircraft/ACTUAL_737_FOLDER" -o 737-tmd-inventory.json
```

The output contains relative filenames, control actions, message identifiers,
qualifiers, values, and relevant sender/input metadata; no geometry or complete
commercial aircraft files. Files that are not readable text are reported as skipped.

Install the new diagnostic DLL, load the 737 (in flight for AP engagement tests),
and operate the virtual MCP: FD L/R, A/T ARM, SPEED, HDG SEL, LNAV, VOR/LOC,
APP, LVL CHG, VNAV, ALT HOLD, V/S, CMD A/B and disconnect. Only test modes
that are available in the existing flight conditions. Pause a second between actions.
Send the generated inventory and `winctrl-pap3.log` after closing the sim.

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
3. Disable native Aerofly joystick bindings for the six rotary encoders to prevent duplicate inputs.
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

## Acceptance test (737-800 NG)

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

## Binding specification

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
- No autopilot pushbuttons, C/O or LED feedback yet.
- Unknown aircraft are not controlled. 737 detection uses substring matching
  in Aircraft.Name; same logic as validated ALT alpha.
- Separate pending values per field absorb rapid rotations; no optimistic
  display values; the display uses the last received simulator state.
- Portable tests cover all six encoder inputs, unit round-trips, signed V/S
  display, wraparound and SDK serialization.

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
