# FalloutQuest startup on Quest

On a cold launch, the D29 splash and FalloutQuest wordmark appear for about
five seconds in total. A skips once the file scan is complete. Release the
button between screens. Right stick left or right chooses the game, down opens
its guide, A selects and B returns or exits. The left controller menu button
recentres the panel.

## Installation

Allow storage access in the headset guide. Connect the headset to a PC, allow
USB access and copy the complete Data folder from your PC installation into
the corresponding folder under Internal shared storage.

| Game | Example master location | Runtime |
| --- | --- | --- |
| Fallout 3 | FalloutQuest/Fallout3/Data/Fallout3.esm | Play when ready |
| Fallout New Vegas | FalloutQuest/FalloutNV/Data/FalloutNV.esm | Detection only |

A single installation folder between the game folder and Data also works.
Keep only one copy per game. Recheck in the guide after copying. Header checks
catch missing, unreadable and obviously invalid core files. They cannot
establish that every archive entry is intact.

## Headset verification

- Test a clean launch with permission denied, then grant access and return.
- With no games installed, check both guides, including B and recheck.
- With both games detected, check that only Fallout 3 offers Play.
- Hold A during the splash, between pages and after selecting Play. No press
  should carry through into the original menu.
- Turn before focus, suspend, resume facing another direction and recenter.
  Confirm both eyes show the same choices.
- In a test installation with an unreadable title layout, check that three
  attempts lead to Retry and Back. Check logcat for STARTUP messages.
- With intact files, check Continue, Load and New Game in the original menu.
