#!/bin/sh
# Make dcdsleep-VERSION.tar.gz from dcdsleep-VERSION.tardist, so both hold
# exactly the same programs. Run on IRIX from the package folder; no root
# needed. build.sh runs this.
#
# usage: tarball/make.sh VERSION

VERSION=$1
IN=`pwd`/dcdsleep-$VERSION.tardist
OUT=dcdsleep-$VERSION.tar.gz
WORK=/usr/tmp/dcdsleep.tarball.$$
T=$WORK/dcdsleep-$VERSION

fail() {
	echo "tarball: $*" >&2
	rm -rf "$WORK"
	exit 1
}

[ -n "$VERSION" ] && [ -f "$IN" ] || fail "no tardist for version '$VERSION'"
umask 022
# Install into a throwaway root, with an Xservers for activate to work on.
mkdir -p "$WORK/root/var/X11/xdm" "$T" || fail "cannot create $WORK"
echo ':0 secure /usr/bin/X11/X -bs' >"$WORK/root/var/X11/xdm/Xservers"
/usr/sbin/inst -a -r "$WORK/root" -f "$IN" -I dcdsleep </dev/null \
	>"$WORK/log" 2>&1 || { cat "$WORK/log" >&2; fail "cannot unpack $IN"; }

for f in activate dcdsleep-X libdcdsleep.so; do
	cp "$WORK/root/usr/lib/dcdsleep/$f" "$T" || fail "$f is missing"
done
cp "$WORK/root/usr/bin/dcdsleep" "$T" || fail "dcdsleep is missing"
cp tarball/install.sh tarball/uninstall.sh "$T" && cp ../LICENSE "$T" &&
sed "s|@VERSION@|$VERSION|g" tarball/README.txt >"$T/README.txt" &&
chmod 755 "$T"/*.sh "$T/activate" "$T/dcdsleep-X" "$T/dcdsleep" \
	"$T/libdcdsleep.so" || fail "cannot prepare the files"
(cd "$WORK" && tar cf - dcdsleep-$VERSION) | gzip -9 >"$OUT"
gzip -t "$OUT" || fail "gzip failed"
rm -rf "$WORK"
echo "Built $OUT"
