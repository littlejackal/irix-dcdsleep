#!/bin/sh
# Test the dcdsleep command, built with the pretend driver in fakedcd.c.
# usage: command.sh PROGRAM
prog=$1
failed=0

# check NAME WANTED-EXIT WANTED-OUTPUT ARGUMENT...
check() {
	name=$1 want=$2 text=$3
	shift; shift; shift
	got=`"$prog" "$@" 2>&1`
	code=$?
	if [ $code -eq $want ] && [ "$got" = "$text" ]; then
		echo "ok  : $name"
	else
		echo "FAIL: $name (exit $code: $got)"
		failed=1
	fi
}

FAKE_TMDS=0xff; export FAKE_TMDS
check "status: on" 0 "DVI links on" status
FAKE_TMDS=0xbb
check "status: on, fast clock" 0 "DVI links on" status
FAKE_TMDS=0
check "status: off" 0 "DVI links off" status
FAKE_TMDS=0x12
check "status: unexpected value" 1 "unexpected TMDS value 0x12" status
check "restore still writes" 0 "WRITE 0xff
restored: tmds=0xff" restore
check "hold refuses an unexpected value" 1 \
	"tmds reads 18, not 0xff: nothing written" hold 0 1
FAKE_TMDS=0 FAKE_UID=100; export FAKE_UID
check "status works without root" 0 "DVI links off" status
check "restore needs root" 1 \
	"dcdsleep: restore must be run with root privileges" restore
check "hold needs root" 1 \
	"dcdsleep: hold must be run with root privileges" hold 0 1
unset FAKE_UID
unset FAKE_TMDS
check "status: failed read" 1 "cannot read the TMDS register" status

[ $failed -eq 0 ] && echo "COMMAND TESTS PASSED"
exit $failed
