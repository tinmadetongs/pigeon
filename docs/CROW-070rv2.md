# Crow 0.7.0 rv2 for M-VAVE FM-1

Community fork of The Shrimp Blimp's PIGEON, based on the USB Boot 2 branch at 2b115c4. Firmware changes dated December 18, 2026. See LICENSE and LICENSING.md. The original 0.7.0 passed FM-1 testing, including 44.1 kHz USB input and output on Windows 10 with Voicemeeter. Revision 2 corrects the startup label to CROW 0.7.0. The revision suffix appears only in the package names. The startup graphic uses a two-color palette to keep the firmware reserve intact.

## Variable-rate sampling

CROW 0.7.0 receives mono 16-bit PCM at 44,100 Hz from the computer over USB. The FM-1 is the playback destination on the computer. The sampler filters that stream before storing mono IMA ADPCM at the rate selected by K4. The FM-1 audio return to the computer has its previous settings.

After installation, reconnect USB, reopen the audio application and select the FM-1 output again. Use 44,100 Hz on the host. If the output still only lists 22,050 Hz, close the audio applications and reconnect before testing. The old 22.05 kHz input format is no longer advertised. Keep the verified 0.6.0 package and a pre-upgrade backup. Older loaders can drop rate information.

| K4 choice | Approximate empty-pool time | Ten seconds of encoded audio |
| --- | ---: | ---: |
| 11.025K | 86.75 s | 53.8 KiB |
| 16.537K | 57.83 s | 80.7 KiB |
| 22.050K (default) | 43.37 s | 107.7 KiB |
| 33.075K | 28.92 s | 161.5 KiB |

33.075K stores three frames per four input frames. The 16.537K option stores three per eight, 16,537.5 frames per second. Integer headers store 16537. Times assume a 468 KiB payload and the recorder's 1 KiB reserve. Drum pads, waveforms, storage gaps and temporary copies reduce the available time. K2 seconds or K3 bars can further limit a take. The display rounds down to whole seconds.

### Record two rates in the same song

1. Back up a full session first. Stop the sequencer, release notes and open CHOP / PLAYBACK. Press FX for USB SAMPLER. DRUM PAD also opens the sampler with FX.
2. Before pressing ENV, turn K4 left for 16.537K or farther left for 11.025K. From the default 22.050K, turn K4 right for 33.075K. The rate stays selected until changed or powered off. The screen also shows the remaining seconds.
3. Press ENV to record and ENV to stop. Answer CHOP? with OCT− for one chop or OCT+ for detection. PLAY auditions at the stored speed. K4 now trims the end as before.
4. On a disposable empty song, use SEL twice to store your first whole take. To add to an occupied song, press SAVE during audition instead. K4 selects the target chop and ENV confirms an empty slot. Check any overwrite prompt carefully.
5. Return to the sampler, choose another rate and use SAVE to place the second take in an empty slot. The CHOP / PLAYBACK heading shows the selected chop’s rate. Check both after a restart.

SAVE to a slot needs room for the staged take and rebuilt song at the same time. For a long recording, whole-song replacement can fit where inserting into a slot cannot. Reclaim unused space after a backup. Keeping or deleting chops re-encodes the surviving audio and replaces the alternate layout as described below.

### Import with the included sample loader

- For 33.075K, start with a file recorded at 44.1 kHz or higher. In Clips and sample rates, set Storage rate for each file. The existing MP3 path remains available. If any clip uses IMA, the entire song uses IMA. Clips left on MP3 then use 22.050 kHz IMA. Apply to the local song and verify the size before transfer.
- For individual hits, choose the pad’s import rate before choosing a file. Set the desired rates on the destination pads before batch import. Rate selections apply on import.
- To mix different rates, import the source files as separate clips or split a draft before assigning rates. A single IMA clip starts as one chop. The first slots of a multi-clip import represent whole clips. Additional slices inherit their parent rate. At most 32 chops are addressable per song.
- Use the CROW 0.7.0 loader and firmware together. The new loader checks mixed-rate support before upload. Older editors can drop the rate metadata. Keep an untouched pre-upgrade backup for downgrade. The original emulator and third-party loaders are outside this release.
- On the device, duplicates and splits share the original audio and rate. Collecting or copying to a song or drum pad retains the native rate. Merging across different rates, trimming across another rate and resetting mixed-rate layouts are restricted to protect the assignments. Lower rates trade high-frequency detail for time. Raising a playback pitch does not restore lost frequencies.

### First hardware checks

Record a ten-second spoken count via USB at 33.075K. Check the meter during recording, then check audition and saved playback for duration, natural pitch, distortion and gaps. Repeat at 22.050K for comparison. Try a longer 20–25 second take in an empty backed-up bank to check sustained USB input. Stop if the recorder reports a stream fault or a buffer overrun. Record the exact message and the host output format. Use a short spoken count at each rate. Confirm the duration, pitch and recording meter on the hardware. Test a mixed song, split, duplicate, copy to a drum pad, power cycle and verify the assignments. Export a complete session and check the imported rates in the local loader before using important recordings. The host tests do not measure actual USB throughput or analog output on your device.

## Eight patterns on the FM-1

Press SEL once from the waveform. The first eight white keys select patterns 1–8. K1 also selects a slot. An asterisk below the number means saved and a dash means empty. Selecting an empty destination keeps the current phrase available to edit and save. Save a pattern on PATTERNS and save a song list separately on SONG MODE. When playback is running, press another saved pattern to queue it. Press the queued choice again to cancel.

### Upgrading from CROW 0.4.0

- Use this ZIP's loader. Download a complete .pigeon session before upgrading. Retain that original backup separately. A .kob sample bank alone omits the patterns. Do not update during an interrupted sample reclaim.
- The four original patterns keep their sector pairs. A, B, C and D become 1, 2, 3 and 4. CROW reads the four original song lists and converts them when it next saves metadata. Old firmware cannot read the converted song records and can overwrite slots 5–8. Avoid downgrading with active work.
- The normal sample payload is 468 KiB, previously 500 KiB. The difference is about 2.97 seconds at 22.05 kHz mono IMA ADPCM. About 43.5 seconds is the theoretical payload ceiling at that rate, before waveforms, alignment, drum pads and working space. Other encodings have different durations.
- A valid larger legacy bank keeps its original capacity. If you see REDUCE SAMPLE BANK, pattern slots 5–8 are unavailable until the bank fits. Back up first. Reclaim unused space or use the loader to prepare a smaller copy. Check the indicated size and audition your work before replacing a bank. The size includes storage gaps. Leave extra free space for recording and kit edits, which can require a temporary copy of the kit.
- New full session backups include slots 5–8. Back up again after installing for eight-slot editing. Restoring a four-pattern session replaces only the first four pattern slots. Sample-bank transfers can replace song-list metadata. Keep the full session export. The separate web emulator is outside this hardware release.

### Hardware check

Check existing patterns and song lists first. With a backed-up session, save distinct phrases in 5 and 8. Queue 1, 5 and 8 live. Enter 1, 5, 8, 8 in COMPOSE, save, power cycle and listen in PERFORM. Check external Start, Stop and Continue in SYNC+KEY. Save a complete session and verify that pattern 8 appears in the loader.

## Before installing

Use a backed-up test session. Verify a full flash backup and a session export first. Migration from older firmware can rewrite the boot stub sector. Power loss may require external recovery. Use stable power and direct USB, keep the computer awake and close other MIDI programs. Avoid generic full-flash writes, which can overwrite samples.

1. Extract the ZIP. From the folder containing this file, run `Get-FileHash .\Crow-0.7.0rv2.fwsc` in PowerShell. Compare with SHA256SUMS.txt.
2. With the FM-1 running the working CROW or Pigeon firmware, stop playback and recording. Run `py tools/pigeon_gui.py --port 8872 --no-open` on Windows or use python3 on Linux. Keep it open.
3. Open http://127.0.0.1:8872/pigeon/ in Chrome or Edge. Allow MIDI and SysEx, select the FM-1 ports and verify the backup. Stop if identification or backup fails.
4. Under Firmware update choose Crow-0.7.0rv2.fwsc and Back up and install firmware. Maintain power through restart. If interrupted, keep the exact message and consult the recovery documentation before another write.
5. Check for CROW 0.7.0 on startup and verify existing work. Power cycle again after saving a short USB take. The older Pigeon and Boot 2 documentation describes the parent project and its own package hashes.

## Song Mode

Save the patterns you want in 1–8 first. From the waveform tap SEL twice. K4 selects one of four song lists. Each has 254 steps and stores pattern references and a tempo. All four share the same eight patterns. Changing a saved pattern changes every song that uses it. S1 and S2 still refer to sample tracks. Legacy pre-0.4 arrangements still require manual entry. The desktop chain editor cannot edit these new lists.

Each occurrence takes one step. For two passes of pattern 1 followed by pattern 8, enter 1 1 8. At 120 BPM with 64 sixteenth notes per pattern, 23 entries run 3 minutes 4 seconds and 30 run 4 minutes. Song changes follow the longest populated lane by nominal duration. Align lane lengths for predictable changes.

### Record a performance

1. Empty slots open in COMPOSE. On a populated slot, tap REC while stopped to switch between PERFORM and COMPOSE and return to step 1.
2. On an empty list select the opening pattern with K2. K3 adjusts internal tempo. Tap PLAY to start recording, or arm for external Start.
3. Use the first eight white keys for 1–8. The last choice before the boundary wins. Leave the keys alone to write another occurrence of the same pattern. A step is written when its pattern starts. Stop during the last pattern to keep that entire entry.
4. Existing entries play through until the last one, where you can queue the extension. To extend quickly, use K1 to select the last entry before PLAY. At END on a populated list PLAY starts at step 1. Recording stops at capacity.
5. Stop with PLAY internally. With external sync stop the master and tap PLAY to disarm. Let voices finish, then tap SAVE on the Song Mode page. Look for SONG SAVED and the star disappearing. Tap REC to select PERFORM before auditioning, so playback does not append steps.

### Program steps

In stopped COMPOSE, K1 selects a step or END. White keys 1–8 write or replace and advance. K2 changes the current entry in place. OCT+ inserts a duplicate at the cursor, shifting later entries forward. OCT− deletes and closes the gap. FX twice clears the working list. SAVE commits a clear. LFO twice reloads from flash and discards unsaved edits. Save or reload before switching slots. A star marks unsaved work. Verify your saved song after restarting. Keep a backup before using older firmware or replacing a sample bank, which can erase song metadata.

### Sync and playback

PERFORM starts from step 1. Internal playback stops at the end. External playback loops the whole list until the master stops. Tap PLAY on the Song Mode page to arm before sending Start. Stop pauses, Continue resumes, and a fresh Start rewinds. Tap PLAY after Stop to disarm. An unarmed external Start plays the editable sequence.

In MENU → MIDI → MIDI IN select one of the two clock-following modes.

| Mode | Clock and transport | Incoming keyboard |
| --- | --- | --- |
| SYNC | USB or TRS | Channel messages ignored |
| SYNC+KEY | USB or TRS | Note On and Note Off using the TRACK channel assignments |

Both modes follow an external master. Neither transmits a new clock or forwards clock to another machine. USB SysEx remains available for tools. SYNC+KEY filters program changes, pitch bend, aftertouch and controllers, including sustain. Local keys are available in both modes. Tempo timing takes priority over SAMPLE END.

### Launch 1–8 live

From the waveform press SEL once for PATTERNS. Select a saved starting slot while stopped, then tap PLAY on the FM-1 to arm it. Start the master. Use the first eight white keys on PATTERNS to queue 1–8. Press the pending choice again to cancel it. Turn K2 left during playback for the next bar or right for the current pattern end. Stop the master and disarm before returning to editing. The last active slot becomes editable.

Stop and disarm before switching between live launching and song playback.

### WK-1800 test

Choose SYNC+KEY. Set S2 CHANNEL to 6 if that is the keyboard output channel. Set S1 and DRUM to other distinct channels or OFF to keep incoming notes off those tracks. Leave Song 2 unmuted. For live playing only, leave the Song 2 sequence lane empty or silent. In MIDI-OX pass System Realtime and Note On/Off. Avoid routing the same notes twice.

Use two saved equal-length drum patterns. Enter 1 1 8. Select PERFORM and arm Song Mode and start the external master. Listen for 1, 1, 8, 1, 1, 8 while playing Song 2 from the keyboard. Pause during pattern 8 and verify Continue resumes there, then Stop and Start to verify pattern 1 begins again. Test the launcher separately.

The first USB or TRS source to issue Start or Continue owns the clock for that run. Clock pulses alone do not start transport. Stop or approximately 500 ms without clock releases ownership. A paused song or launcher stays loaded. Local PLAY cannot stop a running external transport. Disarm after stopping to release the editor and allow pending automatic saves.

## Six audio buses

Each bus sums its own audio from any number of assigned chops on Song 1 and Song 2. The six mono sums have separate faders, stereo pan positions, mutes and post-fader effect sends. They feed the existing stereo master. The drum kit stays on its own channel. Voice limits, sample storage and the bank format are unchanged.

### Route a chop

1. Select Song 1 or Song 2. From the home waveform press ARP to open MIXER / LEVEL.
2. Press SEL for BUS MIX, then ENV for CHOP / BUS ROUTE.
3. K1 selects a chop. K2 selects DIRECT or bus 1–6. The keys audition chops here. Retrigger after changing the route. Sustaining voices keep the destination they started on.
4. K3 and K4 adjust the destination bus level and pan for every chop sharing it. DIRECT uses the original song channel. ENV returns to BUS MIX.

For example, route kick chops from either song to bus 1, snares to 2, hats to 3, bass to 4, melodic chops to 5 and vocal cuts to 6. A kick from Song 1 and another from Song 2 can play together and share the same bus controls.

### Mix and perform

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| BUS MIX | Bus 1–6 | Level | Pan | Right mutes, left unmutes |
| BUS SENDS | Bus 1–6 | Delay | Chorus | Reverb |
| CHOP / BUS ROUTE | Chop | Destination | Bus level | Bus pan |

On BUS MIX or BUS SENDS, tap the first six white keys from the left to toggle mutes. X replaces each muted bus number. Keys on these two pages control the mixer and do not enter notes. Press FX to switch between mix and sends. SEL returns to the original mixer, EDIT goes home, and SEQ opens the sequencer. Mutes stay active after leaving the mixer and reset on reboot.

Bus level 112 is unity. Pan runs from −64 through center 0 to +64. Sends start at zero. Source track mute and solo still apply. Routed chops bypass the song fader, pan, compressor, inserts and sends. Their own sample and envelope controls stay active. Use the bus sends to feed the shared effect processors. Muting stops new dry signal and new sends with a short ramp. Existing effect tails may ring out. A muted voice keeps its place and still uses polyphony.

### Saving and first test

Routing is stored with each chop. The six level, pan and send settings share one device mixer record, independent of pattern slots. Stop, release all keys and allow the usual automatic metadata save before powering off. Older chops default to DIRECT. Keep a full backup before using older firmware or a loader that may rewrite metadata.

Start with the volume low. Route one looping chop from each song to bus 1 and 2, pan them in opposite directions and play both. Mute and unmute each, then route them to the same bus and retrigger. Check the effect sends, restart and verify the saved settings. Finally try all six with your busiest pattern. Check for clicks, dropouts or missed notes on hardware.

## Record a performance

1. Select Song 1 or Song 2 and a gate-responsive chop. Choose TEMPO timing with K2 on the sequencer. A loop can sustain beyond the source duration. A non-looping sample ends when it runs out of audio.
2. Arm REC and start playback. If recording from the stopped step editor, press PLAY before playing keys. In SYNC mode start the external sequencer instead.
3. Hold notes for different lengths. Release each key independently. Stopping or disarming closes outstanding gates. A held note can cross the end of the pattern.
4. Disarm, play back and inspect individual notes with SEQ, piano roll, FX. Save the pattern as usual. A useful check is to hold two notes together, release one after two steps and the other after four.

CROW rounds time held to the nearest existing note length in steps using the division and tempo at the start of the note. The available lengths are 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 and 64. This is step resolution. The motion pool has 128 shared slots for timing and automation. A full pool can prevent a new gate from being stored. Existing nudges are retained. Drum hits, one-shots, latch and SAMPLE END timing retain their trigger behavior. Ratcheted steps use the ratchet timing.

## Play chromatically

On CHOP / PLAYBACK press OCT+ to cycle 6, 8, 12 and OFF. Each song has its own setting, saved with its sample metadata. Stop and let edits save before switching off. The 27 physical keys run in semitone order from internal note 0 through 26. In 6-key mode the first six keys play chop 1, the next six play chop 2, and so on. A single chop repeats across the keyboard. The drum kit keeps its pad layout.

The width applies to live playing, step entry, sequence playback and routed MIDI notes. Sequences store note numbers. Changing the width can reinterpret previously recorded steps. Restore the original width to hear those steps as recorded. Use OFF for ordinary chop mapping and the chop queue. The keyboard covers the first groups only. TRACK mode with an external keyboard provides the full 0–127 range.

## Delete a drum pad

Back up first. Stop playback, disarm recording, release all keys and let sounds finish. Select DRUM KIT, tap the pad, then open DRUM PAD with ENV from the kit home screen. Hold OCT− for one second. Release it and verify the pad number. OCT+ cancels. A second OCT− confirms deletion. Wait for the write and reclaim to finish.

Other pad numbers remain fixed. Empty interior slots share a silent placeholder. Empty trailing slots are trimmed. The last deletion frees the kit audio. A sample referenced by another pad remains in use. Deleting a pad does not erase its sequence steps or source song. The rewrite needs temporary space for the remaining kit. If space is insufficient, keep the backup and free space before trying again. This is storage reclamation, not secure erasure.

## Copy song chops to drum pads

1. Back up the session. Stop playback and recording, let notes finish and select Song 1 or Song 2.
2. From CHOP / PLAYBACK press LFO for CHOP / COPY + SPLIT, then SEL for KEEP SELECTED CHOPS.
3. K1 selects a chop. REC toggles its mark. K3 right marks and left unmarks. To clear all previous marks, turn K4 left while K2 still shows a song.
4. Turn K2 past SONG 2 to DRUM KIT. K4 now sets the first destination pad. The bottom line shows the last pad to replace. Empty source slots are skipped. The batch must fit without wrapping.
5. Verify the range before pressing SEL twice. LFO cancels confirmation. Existing audio and pad settings in that range will be replaced. Wait for the first destination pad to open. Wait for edits to save before powering off.

For example, mark chops 2, 7 and 12 on Song 2 and set K4 to 5. They replace pads 5, 6 and 7 in that order. Audition the kit and verify it after a restart before removing your source chops. The copy leaves both songs in place. Replacing the entire bank from the loader later can overwrite the kit.

Each pad gets an independent mono IMA ADPCM one-shot at the source chop’s storage rate from the chop start through its end. This uses the underlying audio in forward order. Song pitch, reverse, gain, playback offset, envelopes, loop settings and effects are ignored. Pad defaults are pitch 0, level 127, decay 0 (full) and choke group 0 (off). The same four drum controls remain available.

The new kit needs temporary space alongside the current bank. CROW tries to reclaim unused space once if needed. If the copy still cannot fit, keep the source, back up and free space before retrying. Do not disconnect power while writing or reclaiming.

## Controls and hardware checks

- Notes repeat across the current chop table starting from MIDI 0. With just chop 1, all keys play it. Each group starts at the saved pitch and rises by semitones. With two chops in 6-key mode, notes 60–65 play chop 1 and 66–71 play chop 2. Empty positions still count, including trailing gaps. A long table can exceed the 128-note range.
- Test Song 2 with TRACK routing, S2 channel 6 and distinct S1 and kit channels. Select a song with a one-entry table, set OCT+ to 6 and hold MIDI note 60, then release. Try 61 and 66. Compare 8, 12 and OFF. Do not overwrite your samples for this test.
- The standard header is restored. The brief S1 or S2 flash shows MIDI activity regardless of the length of a held note. The diagnostic overlay has been removed.
- Record into a song as usual. At CHOP? Y/N, OCT+ chooses original onset detection and OCT− chooses one full chop. PLAY auditions. Trim as usual. SEL and a second SEL confirm whole-song replacement. LFO backs out of confirmation. Drum-pad recording is unchanged.
- To place the take on one key, press SAVE during audition instead. K4 wraps through slots 1–32. ENV saves an empty slot or opens OVERWRITE? Y/N. OCT− returns to selection with the take and trim intact. OCT+ replaces that slot. LFO from selection returns to audition. SAVE always places one trimmed take, regardless of CHOP. The CHOP choice still applies if you return to SEL.
- Select a chop and open CHOP / PLAYBACK. Hold OCT− for one second, release, check the number and press OCT− again to delete. OCT+ cancels. Test cancellation first. Check neighboring slots and the other song after restart.

## Storage limits

SAVE to slot and DELETE CHOP rebuild the selected song using the existing Keep Selected Chops storage path. They **replace the alternate layout with the active layout**. Back up any separate layout first. Surviving audio is re-encoded as IMA ADPCM at its existing rate and repeated edits can affect sound. Temporary free space is needed for the rebuilt song in addition to the take. If space is insufficient, back out to audition and keep the take until you decide what to do. Reclaim before recording when possible.

Delete removes the assignment and compacts unused audio. Shared audio remains while another chop uses it. Empty positions share one 64-sample silent range required by the bank format, including after deleting the last chop. This is not secure erasure. Test with disposable audio before using an important session.

## Verification

Build with ./build-sampler.sh using BUILDING.md. The output retains the upstream build name build/pigeon.fwsc. Run python3 tests/ko_storage_test.py first, then the following commands from the project root.

    gcc -O1 -w -Ibuild/gen -Ifirmware/src tests/ko_reclaim_test.c build/ko-host/*.o -lm -o build/crow-test
    build/crow-test
    sh tests/run_pigeon_recovery_tests.sh

Run the following from the source root. The storage fixture script generates the codec objects and dual-song test bank.

    sh Checks070/check.sh crow_song_test pigeon_workflow_test crow_sync_test ko_arrange_test crow_transport_test ko_sequence_test
    python3 tests/crow_flash_test.py
    gcc -O1 -w -Ibuild/gen -Ifirmware/src tests/pigeon_expanded_bank_test.c build/ko-host/*.o -lm -o build/limit
    build/limit
    node web/pigeon/test.mjs
    node web/pigeon/test-capacity.mjs
    node web/pigeon/test-editing.mjs
    node web/pigeon/test-v05.mjs
    gcc -O1 -w -Ifirmware/src tests/usb_sample_test.c -lm -o build/usb07
    build/usb07
    sh Checks070/high.sh
    sh Checks070/rates.sh
    sh Checks070/bank.sh
    python3 tests/crow_loader_browser_test.py
    sh Checks070/midi.sh
    sh Checks070/pads.sh
    sh Checks070/bus.sh
    python3 tests/brand_splash_test.py

The browser test uses Python Playwright with Chromium. Set CROW_CHROMIUM to the executable path if necessary. Checks070 includes the build, sequencer, MIDI, storage and recovery logs. The official V15 restore test was skipped because the stock package was unavailable. Test on a disposable session before using valuable samples.
