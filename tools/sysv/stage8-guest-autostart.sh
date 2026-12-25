#!/bin/sh
# Stage 8 guest installer: wire the desktop session to start at boot instead of
# the stock UnixWare xdm login dialog.
# Usage (as root in the guest): sh stage8-guest-autostart.sh kde|xfce [script]
# The desktop session script defaults to /tmp/stage8-kde-session.sh or
# /tmp/stage8-xfce-session.sh.
set -x

MODE="$1"
SRC="$2"
if [ -z "$MODE" ]; then
    echo "usage: $0 kde|xfce [session-script]" >&2
    exit 2
fi
if [ -z "$SRC" ]; then
    case "$MODE" in
        kde)  SRC=/tmp/stage8-kde-session.sh ;;
        xfce) SRC=/tmp/stage8-xfce-session.sh ;;
        *) echo "unknown mode $MODE" >&2; exit 2 ;;
    esac
fi
if [ ! -f "$SRC" ]; then
    echo "missing session script: $SRC" >&2
    exit 1
fi

mkdir -p /usr/local/sbin /etc/rc2.d /work
cp "$SRC" /usr/local/sbin/reunix-desktop
chmod 755 /usr/local/sbin/reunix-desktop

# Disable the stock xdm graphical login (S69xdm) so our X server owns :0.
if [ -f /etc/rc2.d/S69xdm ]; then
    mv /etc/rc2.d/S69xdm /etc/rc2.d/xdm.disabled
fi

# Boot-time launcher (rc2 runs S* scripts with argument "start").
cat > /etc/rc2.d/S99reunix-desktop <<'EOF'
#!/bin/sh
case "$1" in
  start)
    /usr/local/sbin/reunix-desktop > /work/reunix-desktop-boot.log 2>&1
    ;;
esac
exit 0
EOF
chmod 755 /etc/rc2.d/S99reunix-desktop

echo "AUTOSTART_INSTALLED mode=$MODE"
ls -l /usr/local/sbin/reunix-desktop /etc/rc2.d/S99reunix-desktop /etc/rc2.d/xdm.disabled 2>&1
