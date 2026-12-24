# irix-dcd-powersave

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

Experimental, and tested on one machine only:

- coyote, an SGI Tezro running IRIX 6.5.30
- V12 graphics (`gfxinfo`: BUZZ B.2, PB&J 1, 128 MB) with the DCD option
- two Dell U2417H monitors on DVI-to-HDMI connections, each at
  1920x1080 in the `2@1920x1080_60_ds` format

| Check | Result |
| --- | --- |
| Signal off at the power-off step, back on wake, both monitors | works |
| One monitor's link off until full sleep, then on again (manual tool) | works |
| Full sleep and wake of both monitors through the library | not yet tested |
| Reboot, logout with the links off, video format changes | not yet tested |

It relies on an undocumented driver command and hardware register, worked out
by studying the IRIX 6.5.30 kernel and X server. **It writes to graphics
hardware. Use it at your own risk**, and only if you can get a root shell
without the display, such as on a serial console. Do not expect it to work with
other graphics boards. Other IRIX releases are untested.

## Install

You need the MIPSpro C compiler. As root, on the SGI:

```sh
cd install
./install.sh
```

The script builds the library, tests it against pretend registers, and stops
without changing your X setup if anything fails. It then:

- adds `/usr/local/dcdsleep`
- adds `/var/X11/xdm/Xservers.dcdsleep`
- points the link `/var/X11/xdm/Xservers` at that new file

It expects `Xservers` to be a link to a file with a `:0 secure /usr/bin/X11/X`
line, and stops otherwise.

Restart X to start using it. **This closes your desktop session**, so do it from
a serial console or network login:

```sh
/etc/init.d/xdm stop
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

## If something goes wrong

As root, from a serial console or network login:

| Problem | Command |
| --- | --- |
| Screens stay dark | `/usr/local/dcdsleep/dcd_tmds restore` |
| Start X without the library | `touch /usr/local/dcdsleep/disable`, then restart X |
| Remove everything | `/usr/local/dcdsleep/uninstall.sh`, then restart X |

The start script runs X normally if the library is missing or does not load.

## What is here

- `dcdsleep.c`: the library
- `install/`: install, start and undo scripts
- `tests/`: a test program with pretend registers; it touches no hardware
- `dcd_read.c`: reads three DCD registers
- `dcd_tmds.c`: switches links off for a set time, then on again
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
