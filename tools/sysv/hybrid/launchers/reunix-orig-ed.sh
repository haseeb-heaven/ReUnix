#!/bin/sh
# ORIGINAL (AT&T System V) app launched in the KDE kvt terminal host.
exec /work/reunix/bin/kvt -vt_bg black -vt_fg white -T "[ORIGINAL] ed - AT&T System V /usr/bin/ed" -e /usr/bin/ed /work/reunix/ed_scratch.txt
