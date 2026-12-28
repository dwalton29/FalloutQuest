# FalloutQuest startup on Quest

The D29 logo fades in, followed by the original FalloutQuest logo. Press A to
skip after the game folders have been checked.

Aim either controller at a cog or game name and squeeze its trigger to select.
The guide links and recovery buttons also accept trigger input. A missing game
opens its guide. New Vegas remains unavailable even when files are present.
Release the trigger before choosing again. Press the left controller menu
button to recenter.

The right stick and A also work. B returns or exits. The original in-game
Fallout 3 title screen keeps its existing controls and typography.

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
- Point each hand at both cogs and at the guide and recovery buttons. Press
  in the gap and move onto a game while holding. No launch should occur.
- Turn before focus, suspend, resume facing another direction and recenter.
  Confirm both eyes show the same choices.
- In a test installation with an unreadable title layout, check that three
  attempts lead to Retry and Back. Check logcat for STARTUP messages.
- With intact files, check Continue, Load and New Game in the original menu.
