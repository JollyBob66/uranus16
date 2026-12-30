# Backup of the FM-1's sounds from the editor: design

Approved by the owner on 2026-12-30.

## Why
Nobody's own sounds may be lost, and version 1.1 will change how sounds are stored. Before that, everyone should be able to put the
sounds that are on their FM-1 into a file, and put them back.

## Goals
- One button in the editor saves every sound stored on the FM-1 (slots 1-256) in a file on the computer.
- Another puts such a file back, after showing which slots change and getting a yes.
- Works with every released version (1.0 to 1.0.3). No new firmware.

## Not goals
- Sounds that were not saved with SAVE.
- Sequences, drum patterns and settings: they are in the host's settings record, which no command reads. That needs new firmware (1.1).
- Picking single sounds out of a backup.

## What would make it a failure
Any way in which a sound disappears without the owner having seen it and having a file with it.

## Approaches
1. **The host's own bank commands (chosen).** fm1-dock, at the commit all our releases are built on, answers BANKS, BANK_READ and BANK_WRITE over
   USB SysEx. Only the web page has to change.
2. A transfer of our own in the module (`data()` and CCs). More work, needs a release, cannot rescue sounds from 1.0-1.0.3. Rejected.

## How it behaves
- In the Library drawer, a part called **My FM-1** with **Back up all sounds** and **Restore from file**.
- Backup only reads. The file is `URANUS 16 backup YYYY-MM-DD.hbk`, fm1-dock's own preset file format, so that its page and `tools/dock.py` can
  read it too. The status says how many of the 256 slots hold a sound.
- Restore: the file is checked, the FM-1 is read, and what is on it now is saved in a file of its own first. Then the editor lists the slots that
  change, and names the sounds that would be gone. Nothing is written before **Restore** is pressed.
- What is on the FM-1 is read again just before writing. If it is not what the list was made from, nothing is written and a new list is shown.
- After writing, everything is read back and compared.
- The FM-1 takes a half (128 slots) only when all of it has arrived whole. A cable pulled out leaves the old one.
- A half that is not in the file (it was never saved to) is left as it is on the FM-1. Nothing is ever erased.
- The synth starts again when a half is written: the sound stops for a moment, and an unsaved sound on it is lost. The list says so.
- The browser is asked for SysEx only when one of the two buttons is used. Connecting as before asks for nothing new.
- Nothing is written to a device that has not answered that it runs URANUS 16.

## Left to the builder
Wording, layout inside the drawer, timeouts.
