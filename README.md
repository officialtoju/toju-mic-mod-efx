# TOJU MIC MOD EFX

A microphone-modeling effect plug-in. Record with one mic, then make it sound like another.

| Platform | Formats |
|----------|---------|
| Windows  | VST3, Standalone |
| macOS (Intel + Apple Silicon) | VST3, AU, Standalone |
| AAX      | Off by default (see below) |

## Mics

Modeled and source options: **Scarlett Studio**, **Neumann U87**, **Shure SM7dB**,
**Neumann TLM 102**, **Neumann TLM 103**, plus **Generic Dynamic** and **Generic Condenser**.

## Controls

| Control | What it does |
|---------|--------------|
| Source Mic | The mic you actually recorded with. Its tonal colour is removed. |
| Modeled Mic | The mic you want to sound like. Its tonal colour is applied. |
| Proximity | Close-up bass boost, scaled by how directional the modeled mic is. |
| Low Cut | High-pass filter, 20 to 300 Hz (bottom of the range is Off). |
| Off-Axis | Simulates singing off to the side: high-frequency loss and a mid dip. |
| Drive | Gentle, mic-specific saturation (2x oversampled). |
| Mix | Dry/wet blend. |
| Input / Output | Gain in dB, with level meters. |
| Bypass | Host-visible bypass. |

The display at the centre shows the combined tonal change from source to model.
Choosing the same mic for both gives a flat response.

## Important: what the "models" are

The mic models are hand-tuned EQ curves plus saturation, based on published
frequency-response characteristics. They are **not measurements** of real mics
and will not match any real mic or other products exactly. Edit the curves in
`Source/MicModels.cpp`. Mic names are trademarks of their owners; this project
is not affiliated with or endorsed by them.

## Building

Requires CMake 3.22+ and a C++17 compiler (Visual Studio 2022 on Windows, Xcode on macOS).
JUCE 8 is downloaded automatically.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Output goes to `build/TojuMicModEFX_artefacts/Release/`.

GitHub Actions builds both platforms on every push. Pushing a tag like `v1.0.0`
attaches zipped builds to a GitHub release.

### AAX

AAX needs Avid's SDK and developer agreement. Once you have them, configure with
`-DTOJU_BUILD_AAX=ON` and point JUCE at the SDK (`juce_set_aax_sdk_path`).

### Notes on distribution

- macOS builds are ad-hoc signed but not notarized. After unzipping, run
  `xattr -dr com.apple.quarantine <file>` on each plug-in/app, or sign and
  notarize with an Apple Developer ID to remove that step.
- Windows builds are not code-signed, so SmartScreen may warn.
- Check JUCE's licence (AGPLv3 or commercial) before selling the plug-in.

## Logo

`assets/toju-logo.svg` is embedded in the UI. The current file is a vector redraw
of the TOJU wordmark. Replace it with your original SVG artwork and rebuild.
