#!/bin/sh
# HYBRID editor: KDE 1.1.2 front-end driving the original AT&T System V /usr/bin/ed.
exec /work/hybrid/bin/reunix-ed "${1:-/work/hybrid/demo.txt}"
