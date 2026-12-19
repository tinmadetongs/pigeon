# CROW 1.0.0rv2 • First install from stock FM-1 V16

This is a complete FM-1 application, update loader and recovery stub. No previous CROW or PIGEON installation is required. Use the supplied Python installer for first installation. The sample loader expects sampler backup support that stock firmware lacks.

## Windows

1. Back up anything you need using the current firmware's tools. Treat stock sounds, settings and projects as potentially lost. This installer does not migrate or back up stock data. Keep the original vendor file separately.
2. Fully charge the FM-1. Use a direct USB data cable and stable computer power. Disable sleep for the session. Close MIDI-OX, DAWs, other MIDI utilities and web MIDI tabs. Connect only one FM-1, running its normal firmware.
3. Extract the entire ZIP. With Python 3 and the Windows Python launcher installed, open PowerShell in the folder containing CROW-1.0.0rv2.fwsc. Run these commands separately.

```powershell
py -m pip install mido python-rtmidi
py tools/fm1_install.py --info
```

4. For stock V16 check that the device reports FM-1_016. An existing CROW installation may report FM-1_900. If the identity is unexpected, stop. Do not use --force.
5. Run the installer and verify the package and connected device before confirming.

```powershell
py tools/fm1_install.py CROW-1.0.0rv2.fwsc
```

6. Leave power and USB connected through both update stages and device rediscovery. The first installation has a brief interval while the recovery stub itself is written when interruption can leave the unit unbootable. Wait for completion and FM-1_900. Verify CROW 1.0.0rv2 on the splash, then check a cold boot, USB audio and sample save/reload.
7. If the installer loses the device, keep power connected. Check --info after the device finishes reconnecting. If it reports update loader mode, rerun the same CROW package to finish. If unidentified or refused, stop and retain the output. The bundled installer has no verified V16 rollback path.

## Verification scope

The supplied V16 package SHA-256 is d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5. The stock file is excluded from this distribution. Host checks use its complete 0xA9000-byte flash payload and the CROW loader. They simulate staging and the MIDI exchange. They do not execute the vendor firmware or verify physical USB handoff. Reverse loading of the larger V16 image with the CROW loader was refused before erase. Keep the safeguards enabled.
