#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 dcc-printer-plugin contributors
# SPDX-License-Identifier: GPL-3.0-or-later
# Start/stop a user-space IPP Everywhere printer and register it with CUPS.
# No root is required when the current user is in the CUPS administration
# group (lpadmin on Debian/Deepin, sys/wheel or equivalent on Fedora).
set -euo pipefail

NAME="${DCC_VIRTUAL_PRINTER_NAME:-DCC_Virtual_Printer}"
PORT="${DCC_VIRTUAL_PRINTER_PORT:-8631}"
BASE="${TMPDIR:-/tmp}/dcc-printer-virtual"
SPOOL="$BASE/spool"
OUTPUT="$BASE/output"
PIDFILE="$BASE/ippeve.pid"
LOG="$BASE/ippeve.log"

usage() {
    cat <<EOF
Usage: $0 {start|stop|add|remove|status}

  start   start ippeveprinter on 127.0.0.1:$PORT
  add     register "$NAME" in CUPS (requires CUPS admin rights)
  stop    stop the ippeveprinter process
  remove  remove "$NAME" from CUPS
  status  show the CUPS queue state
EOF
}

start() {
    mkdir -p "$SPOOL" "$OUTPUT"
    if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
        echo "ippeveprinter already running (pid $(cat "$PIDFILE"))"
        return
    fi
    setsid ippeveprinter \
        -p "$PORT" -n localhost \
        -m "Virtual IPP Printer" -M "DCC" -l "Test Lab" \
        -D "$OUTPUT" -d "$SPOOL" -k \
        "DCC Virtual Printer" >"$LOG" 2>&1 &
    echo $! >"$PIDFILE"
    sleep 1
    echo "started ippeveprinter (pid $(cat "$PIDFILE"), port $PORT)"
}

stop() {
    if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
        kill "$(cat "$PIDFILE")"
        rm -f "$PIDFILE"
        echo "stopped ippeveprinter"
    else
        echo "ippeveprinter is not running"
    fi
}

add() {
    lpadmin -p "$NAME" -E \
        -v "ipp://localhost:$PORT/ipp/print" \
        -m everywhere \
        -D "DCC Virtual Printer" \
        -L "Test Lab"
    echo "added CUPS queue $NAME"
}

remove() {
    lpadmin -x "$NAME"
    echo "removed CUPS queue $NAME"
}

status() {
    lpstat -p "$NAME" -l 2>/dev/null || echo "$NAME is not registered in CUPS"
}

case "${1:-}" in
    start) start ;;
    stop) stop ;;
    add) add ;;
    remove) remove ;;
    status) status ;;
    *) usage; exit 2 ;;
esac
