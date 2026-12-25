#!/bin/sh
# HYBRID editor: C11 Xlib front-end driving the original AT&T System V /usr/bin/ed.
exec /work/reunix/bin/reunix-ed "${1:-/work/reunix/demo.txt}"
