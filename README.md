# RAC2 Enhanced Camera — 0.1.0-dev.2

Standalone experimental OpenRAC mod for Going Commando. SDK 1.42.0, declares NTSC-U, PAL, NTSC-U v2; in-game testing is still required for each disc.

## Usage
Open Pause > Options > Enhanced Camera. This is an additional native page drawn by the game, not an overlay or Native+ dependency. The existing Camera page and its three presets are untouched. Use Left/Right on Camera speed to step one level, or Adjust by 10 for faster navigation. Triangle backs out and saves to the launcher settings. Cross on Reset restores 50. If both native pause mod slots are occupied, use the launcher setting instead. Loading another menu replacement (such as Native+) may conceal the new entry.

The 1–100 scale is relative to the existing game's camera preset (and any OpenRAC camera multiplier). 1 = 25%, 50 = 100% (unchanged), 100 = 300%. Set the original camera speed to 3 if you want the highest available range. The mod adjusts horizontal analogue follow-camera turning only; it does not change tilt target, first-person, vehicle, cutscene or native mouse sensitivity. Responsive camera prediction may not account for this multiplier; test with responsive controls enabled and disabled.

## Building
ForgeDock: import the source ZIP, Release Windows x64; standard SDK fetch and CMake build. Or run build.cmd (requires Python, CMake, and VS C++ tools). Optional argument is the path to an already extracted SDK.
Manual:
```sh
python tools/fetch_sdk.py
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
python .sdk/openrac-mod-sdk-1.42.0/tools/package_mod.py build/package/rac2_enhanced_camera -o dist
```

## Test checklist
- Start with only this mod enabled. In a level, open Pause > Options > Enhanced Camera.
- Check 50 is equivalent to vanilla. Test 1, 25, 75, 100 with the same original preset; right and left movement should remain correctly inverted with native inversion.
- Check no wrap at endpoints, hold directions, coarse changes, reset, menu exit and persistence across relaunch.
- Check neutral stick, auto-camera, camera collision, aiming, level changes and cutscenes. Confirm native mouse and first-person behaviour unchanged.
- Repeat on NTSC-U, PAL and NTSC-U v2. Send logs if the menu item is missing or the camera does not change. A diagnostic line appears on first nonzero scaled turn.
- Test with responsive controls enabled/disabled; report visible snapping or jitter.

## Vertical speed diagnostic
Tilt (up/down) is not scaled yet because we don't know whether the game's tilt value is a per-tick rate or a target angle. To find out, turn on **Log camera stick values** in the launcher (it also takes effect mid-game). While the right stick moves, the log gets a `Camera trace:` line a few times a second with the raw `turn` and `tilt`, plus one line marked `(stick released)`. Hold the stick up, then down, then let go, and send the log. If tilt returns to 0 on release and flips sign with the stick, it's a rate and can be scaled like turning. Leave the setting off in normal play.

## Known limitation / next phase
SDK 1.42.0 exposes the follow-camera stick hook and native mod pages but not the original Camera page's update/draw as hook points. OpenRAC's host code explicitly uses a 3-entry text table for the original speed row. This build uses the supported native page API instead of modifying unverified memory. True replacement of the stock Camera Speed row is not implemented.

## Development validation
Compiled the plugin and the test harness with GCC 14 against headers fetched from the SDK 1.42.0 tag. Both normal-menu and refused-menu tests passed; the SDK manifest checker accepted the manifest. No live RAC2 process, Windows compiler, or CMake executable was available in the development environment, so the Windows/ForgeDock build and actual camera/menu behaviour are not yet verified.

## CI and releases
Pushes to main/dev/development and pull requests run the six-platform build matrix. Each platform is packaged by the pinned OpenRAC SDK; the merge job checks all six outputs and creates the combined ZIP and SHA256SUMS. Tags matching the manifest version trigger attestation of the exact ZIP assets and publication. A main commit titled `release: publish v<version>` instead creates the matching tag and dispatches the tag build, avoiding duplicate macOS runner requests. Versions with a suffix publish as prereleases (not latest). To change the version, run `python tools/version.py <version>`: it updates the manifest, the C++ query macro and this README's heading together. Run it with no argument to check they match; CI runs that check on every build and before tagging a release, and fails on any mismatch. For a stable release, use a version without a suffix.

Dev.2 is a packaging-only revision: enforce consistent text line endings across CI runners.
