# How it works, and how it was worked out

Everything here comes from one SGI Tezro with V12 graphics, the Dual Channel
Display (DCD) option and IRIX 6.5.30, by reading the installed kernel, X server
and Odyssey module, and by testing on the machine. None of it is documented by
SGI. Points marked **inferred** fit the evidence but were not proven.

## IRIX's own power saver

The X server advertises the DPMS extension but reports the display as not
capable. Its handler for forcing a power level never reaches the hardware, so
changing the capability flag alone would not help.

IRIX has an older mechanism in the screen saver. `xset s TIMEOUT CYCLE` sets
the idle time before the saver and the time from the saver to power-off:

1. `SaveScreens` in `Xsgi` calls `odsyPowerSaver` in `odyssey.so`.
2. For a cycle event, that asks the kernel driver for blanking mode 2 with
   ioctl `0x6f64001e`. On wake it asks for mode 0.
3. The kernel's `odsyBlankScreen` changes the DCD output control register.

`odsyPowerSaver` is registered when the monitor's EDID advertises the active-off
state, or when `moninfo` has a matching entry. The server's default cycle is
600 seconds, and registering the callback sets it to 0. So if
`xset s default` followed by `xset q` shows a cycle of 0, the callback is very
probably registered.

## Why digital monitors stay awake

These are I2C registers on the DCD board:

| Device | Register | Purpose |
| --- | --- | --- |
| `0x17` | 0 | output control |
| `0x1f` | 5 | RAMDAC control |
| `0x1f` | 6 | TMDS (DVI link) control |

Readings during a screen-saver cycle, without the library:

| State | Output control | TMDS control |
| --- | --- | --- |
| Desktop | `0x00` | `0xff` |
| Saver, blanked | `0x08` | `0xff` |
| Power-off step | `0x0e` | `0xff` |

The two extra bits in `0x0e` probably stop the sync signals (**inferred**), which
would suit an analog monitor. The TMDS register does not change, and the test
monitors reported no loss of signal.

## The TMDS control register

The server uses `0xff`, or `0xbb` when the pixel clock is above 165 MHz. It is
written when a video format is loaded.

| Value written | Effect on the test machine |
| --- | --- |
| `0xf0` | channel with the right-hand monitor loses its signal |
| `0x0f` | channel with the left-hand monitor loses its signal |
| `0x00` | both lose their signal |

Writing the original value brings the picture back. Which bit in each half
switches the link off is unknown; the library clears the whole register.

## The register command

Ioctl `0x6f640021` takes a 48-byte structure:

| Offset | Type | Meaning |
| --- | --- | --- |
| 2 | 16-bit | operation: 6 writes one register, 7 reads one |
| 4 | 8-bit | device address, shifted left by one |
| 5 | 8-bit | register |
| 6 | 8-bit | value |
| 8 | 32-bit | port: 1 selects the DCD |
| 12 | 32-bit | status: 0 on success |

The driver runs operations 6 and 7 as whole transactions, under the same lock as
its own DCD blanking code. If one fails, it resets the I2C bus.

A program can send this after opening `/dev/opengl` and attaching to board 0
with `GFX_ATTACH_BOARD`, as `dcd_read.c` and `dcdsleep-cmd.c` do. It must not send
the board management commands, such as `GFX_INITIALIZE` or `GFX_START`.

## The library

`odyssey.so` calls `ioctl` through the normal dynamic linker. IRIX's `rld` can
load an extra library ahead of the standard ones with `_RLDN32_LIST`, and
`dcdsleep` uses that to supply its own `ioctl`:

- Calls other than the blanking request pass straight through.
- For mode 2, it lets the driver blank the screen, then saves the TMDS value and
  clears the register. If the driver call fails, it leaves the links on.
- For any other mode, it puts the saved value back, retrying if needed. If a
  newly loaded video format has already switched the links on, it keeps that
  format's value.
- If the register holds a value it does not recognize, it leaves it alone.
- It logs each switch, with the time, only after reading the register back.

It uses the server's own attached descriptor, so it needs no extra process and
reacts at the moment the server blanks or wakes the screen.

## Dead ends

- **SGIvc sync and blanking controls:** both DCD channels report none.
  `vc_probe.c` shows this.
- **SGIvc monitor commands:** the channel queried reported no monitor protocol,
  and the server's callback appears to ignore normal commands.
- **DDC/CI power commands:** possible in principle through the same driver, and
  might avoid a monitor's own delay before sleeping. Not tried.
- **A kernel module:** it could wrap the driver's blanking entry, but a mistake
  could crash the machine. The library made it unnecessary.
