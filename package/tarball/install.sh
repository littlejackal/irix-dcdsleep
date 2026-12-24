#!/bin/sh
# Install the prebuilt dcdsleep files without inst. Run as root, from this
# folder. X is not restarted. Undo with /usr/lib/dcdsleep/uninstall.sh.
#
# Setting DCDSLEEP_ROOT installs under that folder instead, for testing.

ROOT=$DCDSLEEP_ROOT
DIR=$ROOT/usr/lib/dcdsleep
CONFIG=$ROOT/etc/config
FILES="activate dcdsleep-X dcd_tmds libdcdsleep.so uninstall.sh"

fail() {
	echo "install: $*" >&2
	exit 1
}

[ "`uname -s | cut -c1-4`" = IRIX ] || fail "this is not IRIX"
if [ -z "$ROOT" ]; then
	id | grep '^uid=0(' >/dev/null || fail "run this as root"
fi
[ ! -f "$ROOT/var/inst/dcdsleep" ] ||
	fail "the inst package is installed; run 'versions remove dcdsleep' first"
for f in $FILES; do
	[ -f "$f" ] || fail "$f not found; run this from its own folder"
done
[ -d "$CONFIG" ] || fail "$CONFIG not found"

# dcd_tmds without arguments only prints its usage and exits with 2.
_RLDN32_LIST=`pwd`/libdcdsleep.so:DEFAULT ./dcd_tmds >/dev/null 2>&1
[ $? -eq 2 ] || fail "the library does not load on this system"

umask 022
[ -d "$DIR" ] || mkdir "$DIR" || fail "cannot create $DIR"
# Move each file into place, so a running X server keeps its own copy.
for f in $FILES; do
	rm -f "$DIR/new.$$"
	cp "$f" "$DIR/new.$$" && chmod 755 "$DIR/new.$$" &&
	mv -f "$DIR/new.$$" "$DIR/$f" || {
		rm -f "$DIR/new.$$"
		fail "cannot write $DIR/$f"
	}
done
if [ ! -f "$CONFIG/dcdsleep" ]; then
	echo on >"$CONFIG/dcdsleep" || fail "cannot write $CONFIG/dcdsleep"
fi

/bin/sh "$DIR/activate" "$ROOT" || exit 1
echo "Restart X or reboot to finish. Logging out is not enough."
