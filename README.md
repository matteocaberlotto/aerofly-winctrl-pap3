# Aerofly FS 4 / WinCtrl PAP3

Experimental Windows x64 external DLL for the WinCtrl PAP3 MCP (USB 4098:BF0F).

**0.1.0-alpha3**: one aircraft family (Boeing 737), one knob (ALT), one display (ALT).
No other knob, autopilot button, LED, or cockpit dimmer is bound. This is a source-only
proof of concept; neither the Windows binary nor physical hardware has been validated yet.

## Build (WSL / Ubuntu)

From the repository root:

```sh
make setup
make test
make
```

The first build downloads HIDAPI 0.14.0 via CMake if a compatible package is not
already installed. Output: `build/win/winctrl-pap3.dll`.

Alternatively, use Visual Studio 2022 and CMake in a Windows developer terminal:

```powershell
cmake -S . -B build/native -G "Visual Studio 17 2022" -A x64
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
```

Output: `build/native/Release/winctrl-pap3.dll`.

## Installation

1. Close Aerofly FS 4 and SimAppPro, and any other software controlling the PAP3.
2. Copy the DLL into the actual Windows Documents folder:
   `Documents/Aerofly FS 4/external_dll/` (create the subfolder if needed).
   Do not copy it to the Steam aircraft installation directory.
3. Disable ALT knob bindings in Aerofly's joystick control settings to avoid duplicate inputs.
4. Plug in PAP3 and start Aerofly FS 4. Load a Boeing 737 with its MCP powered.
5. The log is written beside the DLL as `winctrl-pap3.log` (using the Windows Documents known folder).
6. To uninstall, close the simulator and remove the DLL.

Example WSL deployment (adjust username and Documents path; OneDrive redirection may differ):

```sh
make deploy AEROFLY_DIR="/mnt/c/Users/YOUR_USER/Documents/Aerofly FS 4"
```

## Alpha3 encoder correction

Alpha2 on hardware confirmed LCD and one direction of ALT control. Correct the
off-by-one conversion between FlightGear's one-based button numbers and the
zero-based raw HID report indices used by X-Plane. ALT decrement is raw bit 23
(byte 3 bit 7), increment is raw bit 24 (byte 4 bit 0), including the report ID.
The adjacent raw bit 25 (CRS) is ignored. Diagnostics from Alpha2 remain enabled.

## Alpha2 diagnostic

- Watch the physical ALT display as Aerofly starts: the DLL sends **12345** for two
  seconds on HID connection, independently of simulation data. This is a local LCD
  self-test; it does not send an altitude to Aerofly.
- The log records HID collection, report-write/read failures, first input report,
  encoder detents, first SDK UPDATE, first header, aircraft/altitude messages and
  five-second cumulative telemetry summaries.
- Aircraft names are decoded as either SDK String (16-bit) or String8.
- Unknown message payloads are skipped using their declared size.
- If the shutdown summary reports callbacks=0, the simulator did not call UPDATE
  while this DLL ran; if callbacks are positive but parsed=0, inspect the first
  header and parse errors; if altitude reports exist but no aircraft messages,
  we need to investigate aircraft identification before enabling controls.
- No changes to the fixed 100 ft test step or altitude command.

## Acceptance test

- Log starts with "WinCtrl PAP3 0.1.0-alpha3", then "PAP3 connected".
- Log reports `Aircraft: ...` containing 737 and `ALT RX: ... ft`.
- Aircraft selected altitude (not actual altitude) appears on the panel; other LCD windows should be blank.
- Use the virtual altitude knob: the physical display follows.
- Turn PAP3 ALT clockwise and counterclockwise: one detent changes altitude by 100 ft
  in each direction and the virtual MCP display follows.
- Rapid turns should converge to the simulator's reported altitude without drift.
- Leave the 737: ALT commands are disabled; the LCD should blank.
- Close the simulator: LCD is cleared and the HID handle released.

If anything fails, report exact 737 variant, what happened in the virtual and physical
displays, and send the log. If Aerofly crashes or fails to start, remove the DLL and
send its own log (normally `tm.log` under the Aerofly Documents directory).

## Notes

- Official IPACS 2025-06-05 External DLL interface, version 2.
- `Aircraft.Name` and `Autopilot.SelectedAltitude`; latter is Double, ReadWrite, Value,
  Meter. Conversion: 1 ft = 0.3048 m.
- Provisional 737 family detection: substring "737" in short aircraft name; not yet
  validated with the actual Aerofly identifier.
- 100 ft per detent, range 0–50,000 ft (prototype, not a simulator-discovered limit).
- Absolute selected altitude is written via SDK; whether every 737 honors the message
  is the experiment. Readback is authoritative; LCD never assumes the command succeeded.
- LCD initialization/segment mapping/commit and ALT raw button bits 23/24 (FlightGear button numbers 24/25) are taken from the
  established PAP3 integrations. A worker thread handles HID I/O outside the simulator
  callback. The prototype prefers joystick HID collection; interface choice is untested.
- LCD brightness is set to a fixed value at startup, and cleared at shutdown;
  this is not cockpit dimmer synchronization.
- The portable core tests cover message bounds, unit conversion, segment encoding,
  and raw edge detection. No native Windows integration test has been run.
- Source-only release; no third-party binaries are supplied.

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
