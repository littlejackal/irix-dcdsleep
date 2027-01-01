#!/bin/sh
# Build, test and install dcdsleep. Run as root on the Tezro, from this folder.
#
# Adds /usr/local/dcdsleep and /var/X11/xdm/Xservers.dcdsleep, then points the
# link /var/X11/xdm/Xservers at the new file. No SGI file is edited, and X is
# not restarted. Undo with /usr/local/dcdsleep/uninstall.sh.
#
# Setting DCDSLEEP_ROOT installs under that folder instead, for testing.

ROOT=$DCDSLEEP_ROOT
DIR=$ROOT/usr/local/dcdsleep
XDM=$ROOT/var/X11/xdm
X=$ROOT/usr/bin/X11/X
SRC=..
WORK=/usr/tmp/dcdsleep.build.$$

fail() {
	echo "install: $*" >&2
	echo "install: the X configuration has not been changed" >&2
	rm -rf "$WORK"
	exit 1
}

[ "`uname -s | cut -c1-4`" = IRIX ] || fail "this is not IRIX"
if [ -z "$ROOT" ]; then
	id | grep '^uid=0(' >/dev/null || fail "run this as root"
fi
[ -f $SRC/dcdsleep.c ] || fail "run this from the install folder"
[ -x "$X" ] || fail "$X not found"
[ -h "$XDM/Xservers" ] || fail "$XDM/Xservers is not a link; not touching it"
[ ! -d "$DIR" ] || fail "$DIR exists; run its uninstall.sh first"
[ ! -f "$XDM/Xservers.dcdsleep" ] || fail "Xservers.dcdsleep already exists"

TARGET=`ls -l "$XDM/Xservers" | sed 's/.* -> //'`
case "$TARGET" in
Xservers.*) ;;
*) fail "unexpected link target: $TARGET" ;;
esac
COUNT=`grep -c '^:0 secure /usr/bin/X11/X ' "$XDM/$TARGET"`
[ "$COUNT" = 1 ] || fail "$TARGET does not have the expected server line"

echo "Building..."
umask 022
mkdir "$WORK" || fail "cannot create $WORK"
cc -n32 -shared -o "$WORK/libdcdsleep.so" $SRC/dcdsleep.c 2>"$WORK/log" &&
cc -n32 -o "$WORK/dcdsleep" $SRC/dcdsleep-cmd.c 2>>"$WORK/log" &&
cc -n32 -shared -o "$WORK/module.so" $SRC/tests/module.c 2>>"$WORK/log" &&
cc -n32 -o "$WORK/harness" $SRC/tests/harness.c 2>>"$WORK/log" ||
	{ cat "$WORK/log" >&2; fail "build failed"; }

echo "Testing against pretend registers..."
_RLDN32_LIST="$WORK/libdcdsleep.so:DEFAULT" "$WORK/harness" \
	"$WORK/module.so" >"$WORK/log" 2>&1 ||
	{ cat "$WORK/log" >&2; fail "tests failed"; }

echo "Installing..."
[ -d "$ROOT/usr/local" ] || mkdir "$ROOT/usr/local" || fail "no /usr/local"
mkdir "$DIR" || fail "cannot create $DIR"
sed -e "s|@DIR@|$DIR|g" -e "s|@X@|$X|g" \
	-e "s|@CMD@|$DIR/dcdsleep|g" dcdsleep-X.in >"$DIR/dcdsleep-X" &&
sed -e "s|@DIR@|$DIR|g" -e "s|@XDM@|$XDM|g" uninstall.sh.in \
	>"$DIR/uninstall.sh" &&
cp "$WORK/libdcdsleep.so" "$WORK/dcdsleep" "$DIR" &&
echo "$TARGET" >"$DIR/original-target" &&
sed "s|^:0 secure /usr/bin/X11/X |:0 secure $DIR/dcdsleep-X |" \
	"$XDM/$TARGET" >"$XDM/Xservers.dcdsleep" &&
chmod 755 "$DIR" "$DIR/dcdsleep-X" "$DIR/uninstall.sh" "$DIR/dcdsleep" \
	"$DIR/libdcdsleep.so" &&
chmod 444 "$XDM/Xservers.dcdsleep" "$DIR/original-target" &&
grep "^:0 secure $DIR/dcdsleep-X " "$XDM/Xservers.dcdsleep" >/dev/null || {
	rm -rf "$DIR"
	rm -f "$XDM/Xservers.dcdsleep"
	fail "could not write the files; removed them again"
}

# Replace the link in one step, so there is always a valid Xservers.
ln -s Xservers.dcdsleep "$XDM/Xservers.new.$$" &&
mv -f "$XDM/Xservers.new.$$" "$XDM/Xservers" || {
	rm -f "$XDM/Xservers.new.$$" "$XDM/Xservers.dcdsleep"
	rm -rf "$DIR"
	fail "could not switch the link; removed the files again"
}
rm -rf "$WORK"

echo "Installed. It takes effect the next time X starts."
echo "  turn off: chkconfig -f dcdsleep off, then restart X"
echo "  remove:   $DIR/uninstall.sh, then restart X"
