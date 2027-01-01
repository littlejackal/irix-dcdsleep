dcdsleep v@VERSION@: monitor sleep for the Odyssey Dual Channel Display

These are the same prebuilt files as in the .tardist, for installing without
inst. Use one or the other, not both. You need an SGI with Odyssey (V-series)
graphics and the DCD option, running IRIX 6.5.30, and a root login that works
without the display. It has been tested on one machine only and writes to
graphics hardware. Use it at your own risk.

INSTALL
  If you want 24-bit color or other X server options, set up
  /var/X11/xdm/Xservers first. Then, as root, in this folder:

      ./install.sh

  Look for "dcdsleep: active the next time X starts". Then restart X or
  reboot. Logging out is not enough.

SET THE DELAYS
  Use the Screen Saver control panel with the power saver on, or run
  "xset s 300 1200": seconds until the saver, then seconds to power-off.

SEE WHETHER THE MONITORS HAVE A SIGNAL
      dcdsleep status

SWITCH IT OFF OR ON
  As root, then restart X or reboot:

      chkconfig dcdsleep off
      chkconfig dcdsleep on

IF THE SCREENS STAY DARK
  As root, from a serial console or network login:

      dcdsleep restore

REMOVE
  As root, then restart X or reboot:

      /usr/lib/dcdsleep/uninstall.sh

Source and full instructions: https://github.com/littlejackal/irix-dcdsleep
