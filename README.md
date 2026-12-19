# CROW 1.0.0rv2 for M-VAVE FM-1

**[Download CROW 1.0.0rv2 firmware](https://github.com/tinmadetongs/pigeon/raw/refs/heads/crow/CROW-1.0.0rv2.fwsc)** · [Stock V16 installation guide](INSTALL-V16.md) · [SHA-256](SHA256SUMS.txt)

Full release • December 19, 2026

Read [INSTALL-V16.md](INSTALL-V16.md) before installing from stock firmware. Original firmware by TheShrimpBlimp, logo by Dendy0097. See LICENSE and LICENSING.md.

This release retains the features and master output fix confirmed on an FM-1 running Alpha 2. It provides 6 dB mix headroom and stereo peak protection near full scale. The physical stock-to-CROW transition still needs confirmation. ChecksRV2 contains the release build and simulation logs.

## Free sample memory on a drum pad

1. Stop playback. Select DRUM KIT, press ENV, select a pad and press EDIT.
2. Adjust START and END with K1 and K2. K3 scrolls and K4 zooms. Audition the pad. These boundaries auto-save and remain reversible until cropped.
3. Release all keys. Hold OCT− for one second, then release it. Check the pad number and the **CROP PERMANENTLY?** prompt. If you see DELETE instead, cancel with OCT+ and reopen the waveform.
4. Press OCT+ to cancel or tap OCT− again to permanently keep just the highlighted interval. Wait for PAD CROPPED and allow automatic saving to finish. The new range covers the full shortened hit.

Only the waveform page offers permanent cropping. Back up the original first. Trimming just the tail copies the retained ADPCM bytes. Moving the start requires decoding and re-encoding once at the same sample rate. Finish fine adjustments before committing. The shortest supported crop is three samples. The space display rounds down to whole seconds and flash allocation uses sector boundaries.

The device stages a replacement kit before reclaiming space. It can refuse if there is too little temporary space or if shared audio would prevent a net saving. EDIT FAILED / CHECK SPACE indicates an unsuccessful edit. SAVED / CHECK RECLAIM means the edit was saved but compaction needs attention. Do not interrupt power while writing. Check the cropped pad, neighboring pads and available recording time again after a cold boot.

## Before you install

Back up the complete device, including patterns and sample banks. Keep your previous package with that backup. Older firmware may reject patterns containing the new locks, and older loaders may discard new metadata. Use spare patterns and disposable samples for testing. Do not interrupt power during flash writes or space reclamation.

Use the included .fwsc with your usual FM-1 installer. On Windows, run `py tools/pigeon_gui.py` from the extracted folder for the local CROW loader. The loader retains the compatible .pigeon session format. Use the device for new per-sound edits and pad trims. The browser does not provide editors for these new fields.

## Controls and hardware checks

1. Check the black and purple palette, the original bird and signature, and CROW 1.0.0rv2 on startup. Confirm USB recording and playback at 44.1 kHz and WK-1800 clock plus live notes in SYNC+KEY.
2. Stop and open SEQ. OCT+ doubles resolution on a populated track. OCT− halves it. A 16-step sixteenth-note pattern becomes 32 thirty-seconds. Steps 1 and 3 move to 1 and 5. Listen for unchanged gate duration. Return to sixteenths. Try expanding 33 steps to 66 and confirm nothing changes. Hold SAVE for undo.
3. On a step with multiple sounds, open SEQ then ENV for Dynamics. OCT± cycles through ALL and the recorded MIDI note numbers. ENV switches to Pitch and Timing. K1–K4 in Dynamics set velocity, gate, chance and repeats. In Pitch and Timing they set pitch, relative nudge, condition and step cursor. Chance and condition share a field. Individual overrides take precedence over the shared values. Use the roll's note editor for explicit note lengths. Save the pattern, switch away and reload to check both sounds.
4. On a Song waveform press ENV. K1 starts on the current chop, K2 selects an existing target. REC copies K1 over K2. Turn K3 left to swap or right to move. K4 left takes settings from K2 into K1, right duplicates K1. SEL opens the existing batch and cross-bank tools including drum destinations. On the waveform press EDIT and turn K3 left to join or right to split. Release voices before copy or move.
5. On Drum Kit press ENV, pick a pad and press EDIT. K1 changes start, K2 end, K3 scrolls and K4 zooms. Edges are in samples with an exclusive end. Play the pad to audition. EDIT returns. Stop playback, release all keys and wait for KO SAVED before powering off. Reopen the pad and check both edges. Trims are reversible and retain the underlying audio.
6. To clear one bank, select Song 1 or Song 2 and press EDIT, or select Drum Kit and press ENV. Hold OCT− for one second then release. At the single-item delete prompt press SEL. Verify the bank name. At this second prompt OCT− cancels and OCT+ erases the entire named sample bank. **The single-item prompt uses the opposite OCT choices.** Test cancellation first. Check that the other two banks still play after restart. Clearing leaves sequencer patterns intact. A cleared song keeps a short silent placeholder for bank compatibility.

## Limits

- Each populated track stays within its straight or triplet family. Empty tracks may select any division. Conversion rejects unsupported timing such as swing, sample-end timing, ties, slides, repeated hits, hidden data, or positions and nudges that cannot fit. A populated track never expands beyond 64 steps.
- Patterns share 128 automation and lock records across parts. Conversion uses one record per occupied step to retain the original gate time base. Reversing the conversion frees those records. A note override uses one record per changed field. Clearing locks also clears timing overrides. An explicit per-note gate supersedes the roll length. Individual scheduling uses the existing 16 pending notes per part, so dense sustained rolls need hardware testing.
- Reverb and compression are disabled to fit the image. Delay, chorus, drum crush, filters, tempo sync, MIDI modes, the six buses and the existing sample pool remain. Existing reverb and compressor data fields are reserved for compatibility.

## Source

Build with `./build-sampler.sh` using the toolchain in BUILDING.md. The inherited output name is build/pigeon.fwsc. SHA256SUMS.txt identifies this build. Checks100 and Checks101 contain historical development tests. Historical documents in docs describe earlier versions. Start with this guide for current controls.
