# RAC2 Enhanced Camera — 0.1.1

Standalone experimental OpenRAC mod for Going Commando. SDK 1.42.0, declares NTSC-U, PAL, NTSC-U v2. Tested in-game on NTSC-U; PAL and NTSC-U v2 are not yet tested.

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

## Known limitation / next phase
SDK 1.42.0 exposes the follow-camera stick hook and native mod pages but not the original Camera page's update/draw as hook points. OpenRAC's host code explicitly uses a 3-entry text table for the original speed row. This build uses the supported native page API instead of modifying unverified memory. True replacement of the stock Camera Speed row is not implemented.

## Development validation
Compiled the plugin and the test harness with GCC 14 against headers fetched from the SDK 1.42.0 tag. Both normal-menu and refused-menu tests passed; the SDK manifest checker accepted the manifest. No live RAC2 process, Windows compiler, or CMake executable was available in the development environment, so that environment could not verify the Windows/ForgeDock build or in-game behaviour. Since then, the CI-built Windows package has been played on NTSC-U: the menu, saving and the horizontal speed change all work.

## CI and releases
CI runs only when a tag matching `v*` is pushed, or when started by hand from the Actions tab; pushes to branches and pull requests do not build. A run builds the six-platform matrix, each platform packaged by the pinned OpenRAC SDK, and the merge job checks all six outputs and creates the combined ZIP and SHA256SUMS. On a tag that matches the manifest version, the exact ZIP assets are attested and published. To release: bump the version and merge to main, then `git tag v<version> && git push origin v<version>`. Versions with a suffix publish as prereleases (not latest). To change the version, run `python tools/version.py <version>`: it updates the manifest, the C++ query macro and this README's heading together. Run it with no argument to check they match; CI runs that check at the start of every build and fails on any mismatch. For a stable release, use a version without a suffix.

0.1.1 is the first stable release. It adds `tools/version.py` and a CI version check, and limits CI to release tags; the mod's behaviour is unchanged from 0.1.0-dev.2.
