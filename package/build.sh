#!/bin/sh
# Build the dcdsleep inst package. Run on IRIX from this folder; no root needed.
# Leaves dcdsleep-VERSION.tardist and dcdsleep-VERSION.tar.gz here. The tar.gz
# has the same files, with scripts to install them without inst.
#
# VERSION is the release, X.Y.Z; below 1.0.0 is pre-release. inst only compares
# whole numbers, so it gets BUILD instead: YYMMDDNNN, where NNN counts that
# day's builds from 001. BUILD must go up every time.

VERSION=1.2.0
BUILD=261231001
DIR=/usr/lib/dcdsleep
SRC=..
WORK=/usr/tmp/dcdsleep.package.$$
OUT=dcdsleep-$VERSION.tardist

fail() {
	echo "build: $*" >&2
	rm -rf "$WORK"
	exit 1
}

[ -f $SRC/dcdsleep.c ] || fail "run this from the package folder"
umask 022
mkdir "$WORK" || fail "cannot create $WORK"
S=$WORK/root$DIR
B=$WORK/root/usr/bin
mkdir -p "$S" "$B" "$WORK/root/etc/config" "$WORK/dist" || fail "cannot create the staging folders"

cc -n32 -shared -o "$S/libdcdsleep.so" $SRC/dcdsleep.c &&
cc -n32 -o "$B/dcdsleep" $SRC/dcdsleep-cmd.c &&
cc -n32 -shared -o "$WORK/module.so" $SRC/tests/module.c &&
cc -n32 -o "$WORK/harness" $SRC/tests/harness.c &&
cc -n32 -Dopen=fake_open -Dioctl=fake_ioctl -Dgeteuid=fake_geteuid \
	-o "$WORK/fake_dcdsleep" \
	$SRC/dcdsleep-cmd.c $SRC/tests/fakedcd.c || fail "compile failed"
rm -f dcdsleep-cmd.o fakedcd.o

_RLDN32_LIST="$S/libdcdsleep.so:DEFAULT" "$WORK/harness" "$WORK/module.so" ||
	fail "tests failed"
$SRC/tests/command.sh "$WORK/fake_dcdsleep" || fail "command tests failed"

sed "s|@DIR@|$DIR|g" activate.in >"$S/activate" &&
sed -e "s|@DIR@|$DIR|g" -e "s|@X@|/usr/bin/X11/X|g" \
	-e "s|@CMD@|/usr/bin/dcdsleep|g" \
	$SRC/install/dcdsleep-X.in >"$S/dcdsleep-X" &&
chmod 755 "$S"/* "$B/dcdsleep" &&
echo on >"$WORK/root/etc/config/dcdsleep" &&
sed -e "s|@VERSION@|$VERSION|g" -e "s|@BUILD@|$BUILD|g" dcdsleep.spec >"$WORK/spec" &&
LC_ALL=C sort -k 5,6 dcdsleep.idb.in >"$WORK/idb" || fail "could not prepare the files"

/usr/sbin/gendist -sbase "$WORK/root" -idb "$WORK/idb" -spec "$WORK/spec" \
	-dist "$WORK/dist" || fail "gendist failed"
# inst and Software Manager show these when the package is opened.
sed "s|@VERSION@|$VERSION|g" README.inst >"$WORK/dist/inst.README" &&
cp "$WORK/dist/inst.README" "$WORK/dist/swmgr.README" || fail "could not add the notice"
(cd "$WORK/dist" && tar cf - *) >"$OUT" || fail "tar failed"
rm -rf "$WORK"
echo "Built $OUT (inst version $BUILD)"

tarball/make.sh $VERSION
