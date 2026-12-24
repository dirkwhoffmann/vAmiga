# Using the Commodore CDTV

The Commodore CDTV is a multimedia player based on the hardware of the Amiga 500. It starts titles directly from compact disc, plays audio CDs, and is operated with a remote control.

## Setting up the machine

The CDTV needs two ROMs: Kickstart 1.3 and a CDTV Extended ROM. The Extended ROM is supported in versions 1.0, 2.3, and 2.7. The original ROMs cannot be shipped with the emulator.

1. Open the **Summary** panel in the settings and choose **Commodore CDTV** from the computer presets. The emulator must be powered off to do so.
2. If the ROMs are not installed automatically, add both of them in the **ROM** panel. The Extended ROM has to be mapped to address `$F00000`, which is the default setting for this machine.
3. Power on the emulator. Without a disc, the CDTV shows its start screen.

Without the Extended ROM, the machine ignores all discs. In this case, a warning is shown in the **Summary** panel.

The CDTV keeps bookmarks and preferences in a battery-backed memory. vAmiga stores them in a file and restores them the next time a CDTV is powered on.

## Inserting discs

The **Cd0** menu appears in the menu bar when the CDTV is selected. Use it to insert or eject a disc. Alternatively, drag a disc image onto the emulator window. Discs can be exchanged while the emulator is running.

Disc images are supported in ISO, BIN, and CUE format. If a disc contains audio tracks, open the CUE file. Otherwise, the music is missing. See [Supported File Formats](../References/FileFormats.md) for details.

If the disc contains audio tracks only, the CDTV starts its built-in CD player. The graphics of CD+G discs are not supported, because the image formats do not contain them.

The disc image is copied into the virtual machine when the machine is saved or a snapshot is taken. After that, the original image is no longer needed. Discs remain in the virtual machine after they have been ejected, because older snapshots may refer to them.

## Using the remote control

Choose **Remote Control...** in the **Cd0** menu to open the remote control. The window floats above the emulator window and leaves the keyboard focus there. You can continue to type while it is open.

The switch at the top determines how the direction pad and the buttons A and B are seen by the Amiga:

| Remote control | Joystick              | Mouse              |
|----------------|-----------------------|--------------------|
| Direction pad  | Joystick in port 2    | Mouse in port 1    |
| A              | First fire button     | Left mouse button  |
| B              | Second fire button    | Right mouse button |

A connected joystick, gamepad, or mouse can be used as well. If it shares a port with the remote control, the Amiga sees the device that was used last.

To select a track in the CD player, enter its number and press **Enter**.

The most important media keys can also be found in the **Cd0** menu:

| Key            | Shortcut                 |
|----------------|--------------------------|
| Play/Pause     | Control + Command + P    |
| Stop           | Control + Command + .    |
| Previous Track | Control + Command + ←    |
| Next Track     | Control + Command + →    |

Some titles process the media keys themselves. In all others, the CD drive reacts to them, e.g., by pausing the music. Rewind and fast forward are only useful in titles that support them. The CD player ignores both keys.

In RetroShell, the media keys are pressed with the command `cd0 press`, e.g., `cd0 press PLAY`.

## Troubleshooting

- **A title does not start**

  The CDTV has 1 MB of Chip RAM, and some titles need nearly all of it. For example, *Xenon 2 - Megablast* does not start with version 2.3 or 2.7 of the Extended ROM on an unexpanded machine. Use version 1.0, or add 512 KB of Fast RAM in the **Memory** panel.

- **The music starts only after pressing Play twice**

  If the drive stops on its own, e.g., at the end of a disc, the CD player needs a second key press. The original software behaves this way.
