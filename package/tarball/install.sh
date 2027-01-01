#!/bin/sh
# Install the prebuilt dcdsleep files without inst. Run as root, from this
# folder. X is not restarted. Undo with /usr/lib/dcdsleep/uninstall.sh.
#
# Setting DCDSLEEP_ROOT installs under that folder instead, for testing.

ROOT=$DCDSLEEP_ROOT
DIR=$ROOT/usr/lib/dcdsleep
CONFIG=$ROOT/etc/config
BIN=$ROOT/usr/bin
FILES="activate dcdsleep-X libdcdsleep.so uninstall.sh"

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
for f in $FILES dcdsleep; do
	[ -f "$f" ] || fail "$f not found; run this from its own folder"
done
[ -d "$CONFIG" ] || fail "$CONFIG not found"
[ -d "$BIN" ] || fail "$BIN not found"
if [ -f "$BIN/dcdsleep" ] && [ ! -f "$DIR/dcdsleep-X" ]; then
	fail "$BIN/dcdsleep exists and is not from this package"
fi

# dcdsleep without arguments only prints its usage and exits with 2.
_RLDN32_LIST=`pwd`/libdcdsleep.so:DEFAULT ./dcdsleep >/dev/null 2>&1
[ $? -eq 2 ] || fail "the library does not load on this system"

umask 022
[ -d "$DIR" ] || mkdir "$DIR" || fail "cannot create $DIR"
# Move each file into place, so a running X server keeps its own copy.
put() {
	rm -f "$2/new.$$"
	cp "$1" "$2/new.$$" && chmod 755 "$2/new.$$" &&
	mv -f "$2/new.$$" "$2/$1" || {
		rm -f "$2/new.$$"
		fail "cannot write $2/$1"
	}
}
# The command first: dcdsleep-X needs it.
put dcdsleep "$BIN"
for f in $FILES; do
	put $f "$DIR"
done
# dcd_tmds is the command's name before v1.2.0.
rm -f "$DIR/dcd_tmds"
ln -s ../../bin/dcdsleep "$DIR/dcd_tmds" || fail "cannot write $DIR/dcd_tmds"
if [ ! -f "$CONFIG/dcdsleep" ]; then
	echo on >"$CONFIG/dcdsleep" || fail "cannot write $CONFIG/dcdsleep"
fi

/bin/sh "$DIR/activate" "$ROOT" || exit 1
echo "Restart X or reboot to finish. Logging out is not enough."
