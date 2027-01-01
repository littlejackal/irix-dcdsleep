#!/bin/sh
# Remove dcdsleep when it was installed from the tar.gz. Run as root. X keeps
# running as it is until you restart it.

ROOT=$DCDSLEEP_ROOT
DIR=$ROOT/usr/lib/dcdsleep
XDM=$ROOT/var/X11/xdm
OLD=Xservers.dcdsleep-orig

fail() {
	echo "uninstall: $*" >&2
	exit 1
}

if [ -z "$ROOT" ]; then
	id | grep '^uid=0(' >/dev/null || fail "run this as root"
fi
[ ! -f "$ROOT/var/inst/dcdsleep" ] ||
	fail "the inst package is installed; use 'versions remove dcdsleep'"
cd "$XDM" || fail "$XDM not found"

if ls -l Xservers | grep 'Xservers.dcdsleep$' >/dev/null; then
	if [ ! -h $OLD ] && [ ! -f $OLD ]; then
		sed 's|/usr/lib/dcdsleep/dcdsleep-X |/usr/bin/X11/X |' \
			Xservers.dcdsleep >$OLD || fail "cannot restore Xservers"
	fi
	mv -f $OLD Xservers || fail "cannot restore Xservers; nothing removed"
	echo "Restored the original Xservers"
else
	echo "Xservers does not point to dcdsleep; leaving it as it is"
fi
rm -f Xservers.dcdsleep $OLD "$ROOT/etc/config/dcdsleep"
rm -f "$DIR/activate" "$DIR/dcdsleep-X" "$DIR/dcd_tmds" \
	"$DIR/libdcdsleep.so" "$DIR/uninstall.sh"
rm -f "$ROOT/usr/bin/dcdsleep"
rmdir "$DIR" && echo "Removed dcdsleep. Restart X or reboot to finish."
