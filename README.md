# irix-dcdsleep

Lets digital monitors sleep on an SGI with Odyssey graphics and the Dual
Channel Display (DCD) option.

IRIX has a screen-saver step that is meant to put monitors into power saving.
On the DCD it blanks the picture and changes the board's output control, but it
leaves the DVI (TMDS) links running. A digital monitor still sees a signal, so
it shows black with its backlight on and never sleeps.

`dcdsleep` is a small library loaded into the X server. When IRIX runs its
power-off step, the library also switches the DVI links off. When you use the
mouse or keyboard, it switches them on again. There is no background process,
and no SGI file is edited.

## Status

v1.2.0. Tested on one machine only:

- coyote, an SGI Tezro running IRIX 6.5.30
- V12 graphics (`gfxinfo`: BUZZ B.2, PB&J 1, 128 MB) with the DCD option
- two Dell U2417H monitors on DVI-to-HDMI connections, each at
  1920x1080 in the `2@1920x1080_60_ds` format

| Check | Result |
| --- | --- |
| Signal off at the power-off step, back on wake, both monitors | works |
| One monitor's link off until full sleep, then on again (manual tool) | works |
| Full sleep and wake of both monitors through the library | works; awake about 2 seconds after moving the mouse |
| Loads and starts normally after a reboot | works |
| `chkconfig dcdsleep off` and `on`, after restarting X and after a reboot | works |
| Log lines when the links switch (new in v1.1.0) | works |
| `dcdsleep status` (new in v1.2.0) | passes with a pretend driver; not yet tested on the hardware |
| Logout with the links off, video format changes | not yet tested |

> [!WARNING]
>
> Aggressively vibecoded on Christmas eve. Do you trust your expensive DCD Odyssey to
> code written by a robot and someone potentially dying of turkey overdose?
> 
> It relies on an undocumented driver command and hardware register, worked out
> by studying the IRIX 6.5.30 kernel and X server. **It writes to graphics
> hardware. Use it at your own risk**, and only if you can get a root shell
> without the display, such as on a serial console. Do not expect it to work with
> other graphics boards. Other IRIX releases are untested.

## Install

You need an SGI with Odyssey (V-series) graphics and the DCD option, running
IRIX 6.5.30, and a root login that works without the display. No compiler is
needed.

1. Download `dcdsleep-1.2.0.tardist` from the
   [releases page](https://github.com/littlejackal/irix-dcdsleep/releases/latest)
   and copy it to the SGI. Use binary mode if you copy it with FTP.

2. If you want 24-bit color or other X server options, set up
   `/var/X11/xdm/Xservers` first. The package changes a copy of whichever file
   is in use when you install it.

3. As root, open the package in Software Manager, or run:

   ```sh
   inst -a -f /path/to/dcdsleep-1.2.0.tardist -I dcdsleep
   ```

   Look for `dcdsleep: active the next time X starts`. If it says `NOT active`,
   nothing about how X starts has changed, and the message says why.

4. Reboot, or restart X as described below. Logging out is not enough.

5. Check that the X server has loaded it. You should see a process number
   followed by `m`:

   ```sh
   /sbin/fuser /usr/lib/dcdsleep/libdcdsleep.so
   ```

6. Set the delays, as described below.

Later versions install straight over this one. Keep a copy of the package off
the SGI, so you can reinstall it after a reformat.

### Install from the tar.gz instead

If you would rather not use `inst`, `dcdsleep-1.2.0.tar.gz` has the same programs
and its own scripts. Use one or the other, not both. As root:

```sh
gzip -dc dcdsleep-1.2.0.tar.gz | tar xf -
cd dcdsleep-1.2.0
./install.sh
```

Then reboot or restart X, and set the delays, as described here.
Everything else is the same.

### Restart X without rebooting

**This closes your desktop session.** As root, from a serial console or network
login:

```sh
/etc/init.d/xdm stop
ps -e | egrep 'xdm|Xsgi'
```

Repeat the `ps` command until it prints nothing. If the old `xdm` is still
running, the new one quits. Then:

```sh
/etc/init.d/xdm start
```

## Set the delays

Use the Screen Saver control panel, or `xset` with two delays in seconds: idle
time before the saver, then time from the saver to power-off.

```sh
xset s 300 1200
```

A second value of 0 turns the power-off step off. Monitors may add a delay of
their own; the U2417H waits 5 minutes after losing its signal.

`xset q` still says the display is not capable of DPMS, and `xset dpms` still
does nothing. This uses IRIX's older screen-saver mechanism instead.

## See whether the monitors are asleep

From a network login, so that you don't wake them (v1.2.0 and later):

```sh
dcdsleep status
```

It prints `DVI links off` or `DVI links on`. It asks the board, changes nothing,
and does not need root. Off means that the monitors have no signal: they are
asleep, or will be after their own delay. The board cannot tell which.

## See when the links switched

The library adds a line to `/var/X11/xdm/xdm-errors` each time it switches the
links off or on (v1.1.0 and later):

```
dcdsleep: 2026-12-26 14:05:12 EST DVI links off
dcdsleep: 2026-12-26 15:40:03 EST DVI links on
```

These are the times the DVI signal stopped and returned. A monitor may go to
sleep later, after its own delay.

## Switch it off and on

As root, then restart X or reboot:

```sh
chkconfig dcdsleep off
chkconfig dcdsleep on
```

Upgrading or reinstalling keeps your choice.

If you point `Xservers` at another file after installing, run
`/usr/lib/dcdsleep/activate` as root to add dcdsleep to it.

## If the screens stay dark

As root, from a serial console or network login:

```sh
dcdsleep restore
```

Before v1.2.0 the command was `/usr/lib/dcdsleep/dcd_tmds`. That path still
works.

If that does not help, switch dcdsleep off and reboot. X also starts normally
by itself if the library is missing or does not load. Library messages and
errors go to `/var/X11/xdm/xdm-errors`, marked `dcdsleep:`.

## Uninstall

As root, use the command that matches how you installed it.

The inst package:

```sh
versions remove dcdsleep
```

The tar.gz:

```sh
/usr/lib/dcdsleep/uninstall.sh
```

Then restart X or reboot. Both put your original `Xservers` back.

## Build from source

You need the MIPSpro C compiler and `gendist`, but not root. On the SGI:

```sh
cd package
./build.sh
```

It compiles everything, runs the tests against pretend registers, and leaves the
`.tardist` and `.tar.gz` in that folder. At the top of `build.sh`, `VERSION` is the release
number and `BUILD` is the whole number that `inst` compares. `BUILD` must go up
every time.

| Release | inst version |
| --- | --- |
| v1.2.0 | 261231001 |
| v1.1.0 | 261226002 |
| v1.0.0 | 261224002 |

`install/install.sh` is an older way to install, without `inst`. It uses
`/usr/local/dcdsleep` and has its own `uninstall.sh` there. Run that before
installing the package.

## What is here

- `dcdsleep.c`: the library
- `package/`: builds the inst package
- `install/`: install, start and undo scripts
- `tests/`: a test program with pretend registers; it touches no hardware
- `dcd_read.c`: reads three DCD registers
- `dcdsleep-cmd.c`: the `dcdsleep` command, installed in `/usr/bin`
- `vc_probe.c`: shows what the X server reports about each video channel
- `how-it-works.md`: the details, and how they were worked out

To build and run the tests by hand:

```sh
cc -n32 -shared -o libdcdsleep.so dcdsleep.c
cc -n32 -shared -o tests/module.so tests/module.c
cc -n32 -o tests/harness tests/harness.c
env _RLDN32_LIST=`pwd`/libdcdsleep.so:DEFAULT tests/harness tests/module.so
```

## License

BSD 2-Clause; see [LICENSE](LICENSE). Not affiliated with or endorsed by SGI or
its successors.
