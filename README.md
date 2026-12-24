# ZI Studio 0.2 — Arrangement Developer Preview

Native Windows x64 DAW prototype. Private development build; not a production-ready DAW. ZI Studio 0.1 was compiled and the user confirmed its audio I/O, basic processing and plug-in tests worked. The new JUCE application and ASIO build require Windows CI and hardware verification.

## What's new
- Responsive resizable native desktop window, custom ZI mark and Windows icon, uncluttered arrangement-first interface, collapsible FX dock.
- Two dedicated recording tracks (vocal and MIDI), plus add/remove/rename independent audio playback tracks. Import authorised WAV/AIFF/FLAC using the toolbar or file drag-and-drop. Multiple clips per audio track, real-time playback from their timeline positions.
- Waveform previews, cursor by ruler click, horizontal zoom/view start, vertical track scrolling. Play from cursor; Stop returns to cursor. Audio clips can be moved by dragging, trimmed at either edge, duplicated, deleted or split at the cursor. To split, choose clip then click ruler at the desired time, then Split. Edits are non-destructive in memory; no original media overwritten.
- Selected track gain/pan, Mute/Solo. Record arm and monitor on the recording track headers. Use headphones and avoid duplicate monitoring. Separate original basic EQ/compressor and third-party VST3 effect chain per vocal/audio playback track. MIDI track accepts one VST3 instrument. FX dock shows the selected track. ZI DSP script applies only to vocal.
- Pattern Rack: load four authorised one-shot samples; left click empty cell = normal, click again = accent, right click = erase; hold left and swipe to paint normal beats, hold right and swipe to erase. Accent is a larger real sample gain (normal 55% of accent), bright teal. No built-in music or drum sounds.
- ASIO build flag enabled for Windows private testing, retains verified JUCE 8.0.6 engine and uses headers from JUCE's official 8.0.13 release where ASIO SDK was added. WASAPI also enabled. Choose ASIO and MiniFuse driver in Audio / MIDI, then sample rate and hardware buffer. Actual round-trip latency depends on driver/hardware/FX; no guaranteed zero latency.
- Bundled VocalForge 0.21 is unchanged, packaged as a separate VST3.

## Build
Windows x64: Visual Studio C++ desktop workload, CMake 3.22+, Git. Run `powershell -NoProfile -File Build-Windows.ps1`. Build uses internet for pinned JUCE downloads. If the external ASIO headers cannot be located, set `ZI_ASIO_SDK` in CMake to your approved SDK directory; build WASAPI-only with `./Build-Windows.ps1 -NoAsio` as a temporary fallback. Do not distribute ASIO-based binaries until you verify Steinberg and JUCE license terms for your chosen distribution model. No Steinberg SDK source is included in this repository. Private test artifacts only.

GitHub Actions workflow downloads `ZI-Studio-Windows-x64`, containing `ZI-Studio-v0.2-Windows-x64.zip` after compilation and tests succeed. Unzip and run ZI Studio.exe; install script optionally installs the app and VocalForge for the current Windows user.

## First test
1. Resize/maximize/restore the window. Select ASIO in Audio / MIDI, choose MiniFuse and verify 64/128 samples if available.
2. Add two tracks, import your own audio, move to different positions, test playback from the ruler. Test split/trim (non-destructive), track Mute/Solo/pan.
3. Arm Vocal, choose centred mono or Stereo input inside FX dock, monitor with headphones, record dry or post-FX from cursor. A new take replaces the visible previous take but previous disk file remains. MIDI recording uses the dedicated MIDI track, current 120 BPM. 
4. Select each audio track; add separate effects, EQ, compressor and test solo. Choose MIDI and load a VST3 instrument.
5. In Pattern Rack load authorised samples, click twice then right erase; test left/right drag and audible gain difference.

## Known limitations
- Dedicated vocal and MIDI recording lanes only; additional lanes are audio playback tracks. MIDI take previews note-ons, no Piano Roll. Vocal and MIDI take editing beyond placement at a recording cursor is not implemented.
- No project persistence, tempo changes, dedicated multi-channel mixer window, plugin automation, PDC, multi-output instruments, sidechain, VST2/CLAP, arbitrary JSFX or full undo history yet. Clips are decoded into RAM; limit 20 million samples each.
- Core tests and new timeline math test verified locally with g++, existing VocalForge DSP/contour checks passed. The full JUCE app, external ASIO header integration, and Windows icon are not yet verified by a completed Windows build. Use only a successfully built artifact.
