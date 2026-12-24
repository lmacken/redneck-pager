#!/bin/bash
# Title: Redneck Rampage
# Description: Redneck Rampage for the Pager
# Author: @lmacken
# Version: 1.0
# Category: Games

# It needs the game's data beside it: REDNECK.GRP, of the free demo of 1997 or
# of the full game.
#   scp REDNECK.GRP root@172.16.52.1:/root/payloads/user/games/redneck/
# Settings, saved games and demos are kept here too.
#
# Copyright (C) 2026 Luke Macken. GNU General Public License version 2 or
# later; see GPL.TXT, and NOTICE.txt for the game's own terms.
#
#   D-pad                walk and turn
#   Red                  fire, also while Green is held
#   Green                open, press
#   Green + left/right   sidestep
#   Green + up           jump
#   Green + down         crouch; again to stand up
#   Power                next weapon
#   Power + down         previous weapon
#   Power + left/right   choose an item
#   Power, held          use it (whiskey, moonshine ...), on letting go
#   Power + up           map
#   Green + Power        save (with the D-pad let go)
#   Red + Green at once  menu (with the D-pad let go): Load Game, Quit Game
#
# With an empty file called fpslog beside it, the game writes down once a second
# how fast it runs: fps.log. With one called classic, it draws light in the 256
# colours the game had in 1997.

PAYLOAD_DIR="/root/payloads/user/games/redneck"
[ -n "$_PAYLOAD_HOME" ] && [ -f "$_PAYLOAD_HOME/redneck" ] && PAYLOAD_DIR="$_PAYLOAD_HOME"
GAME_LOG="${TMPDIR:-/tmp}/redneck.log"
ENGINE="$PAYLOAD_DIR/redneck"

# service: the Pager's own program is stopped for the game; ui: see below
: "${TAKEOVER:=service}"

# The game is dark: the screen's light goes up to this for it, of 16, unless
# the Pager's own setting is higher.
: "${BRIGHT:=12}"

fail() {
    LOG red "ERROR: $1"
    command -v ERROR_DIALOG >/dev/null 2>&1 && ERROR_DIALOG "Redneck: $1" >/dev/null 2>&1
    exit 1
}

cd "$PAYLOAD_DIR" || fail "$PAYLOAD_DIR not found"
[ -f "$ENGINE" ] || fail "the program redneck not found"
chmod +x "$ENGINE"
# (whatever case its name is in: the game looks for this one)
if [ ! -f REDNECK.GRP ]; then
    for F in [rR][eE][dD][nN][eE][cC][kK].[gG][rR][pP]; do [ -f "$F" ] && mv "$F" REDNECK.GRP; done
fi
[ -f REDNECK.GRP ] || fail "copy REDNECK.GRP to $PAYLOAD_DIR first"

# (no more and no longer lines than the Doom payload shows: 8 of 34)
LOG "Redneck Rampage
D-pad=Move  Red=Fire  Green=Open
Green+Up=Jump  Green+Down=Crouch
Green+L/R=Strafe  Green+Pwr=Save
Power=Weapon  Power+Down=Previous
Power+L/R=Item  Hold Power=Use it
Power+Up=Map  Red+Green=Menu
Press any button to start..."
WAIT_FOR_INPUT >/dev/null 2>&1

# It takes about five seconds until the game is on the screen, and the spinner
# turns for the first three, until the Pager's program is stopped. (Not when that
# only lends its screen: nothing would take the spinner away afterwards.)
[ "$TAKEOVER" != service ] || START_SPINNER "Loading Redneck Rampage..." >/dev/null 2>&1

# >>> the screen, the buttons and the buzzer go to the game >>>
# The Pager's own program is stopped for the game and started again after it.
# Bluetooth and PineAP's scanning stop as well: they share one small processor
# with the game.
#
# TAKEOVER=ui, set ahead of these lines, is another way that firmware 1.1.2
# and later have: they hand the screen and the buttons to a payload
# (UI_TAKEOVER) and take them back (UI_RELEASE) with the Pager's program still
# running, and the web interface stays up. But its idle timers run on and see
# no buttons, the game having them: it dims the screen after dim_timeout and
# switches it off after lcd_timeout. If the Pager says no, its program is
# stopped after all.
#
# (INITD, LIGHTS: where the services' scripts and the lights are. The tests
# put stand-ins there.)
: "${INITD:=/etc/init.d}"
: "${LIGHTS:=/sys/class/leds}"

# the D-pad lights as they are now, to put back afterwards
LEDS=$(for f in "$LIGHTS"/*-led-*/brightness; do [ -f "$f" ] && echo "$f=$(cat "$f")"; done)
TOOK=

# the screen's light: as the Pager is set (now, it may be dimmed)
: "${BACKLIGHT:=/sys/class/backlight/backlight_pwm/brightness}"
LIGHT=$(uci -q get system.@pager[0].lcd_brightness 2>/dev/null || cat "$BACKLIGHT" 2>/dev/null)

# and which services run now: the others are not started after the game.
# (A script that does not know "running" shows its help and says yes.)
WERE=" "
for s in php8-fpm nginx pineapd bluetoothd; do
    "$INITD/$s" running >/dev/null 2>&1 && WERE="$WERE$s "
done
again() { case "$WERE" in *" $1 "*) "$INITD/$1" start 2>/dev/null & ;; esac; }

# However this script ends from here on, the Pager gets its screen and its
# services back, the motor is off and all lights are as they were. (bash
# acts on a signal only once the game has ended: to stop a game that
# hangs, kill the game.)
restore() {
    trap - EXIT
    { echo 0 > /sys/class/gpio/vibrator/value; } 2>/dev/null
    for kv in $LEDS; do { echo "${kv##*=}" > "${kv%=*}"; } 2>/dev/null; done
    [ -n "$LIGHT" ] && { echo "$LIGHT" > "$BACKLIGHT"; } 2>/dev/null
    if [ "$TOOK" = ui ]; then
        PINEAPPLE_PINEAPD_RESPAWN on >/dev/null 2>&1
        # (should the Pager's program not answer, starting it again gives
        # the screen back as well)
        UI_RELEASE >/dev/null 2>&1 || "$INITD/pineapplepager" restart 2>/dev/null
    elif [ "$TOOK" = service ]; then
        again php8-fpm
        again nginx
        "$INITD/pineapplepager" start 2>/dev/null &
        again pineapd
    fi
    again bluetoothd
    TOOK=
}
trap restore EXIT
trap 'exit 1' HUP INT TERM

"$INITD/bluetoothd" stop 2>/dev/null
if [ "${TAKEOVER:-ui}" != service ] && command -v UI_TAKEOVER >/dev/null 2>&1 && UI_TAKEOVER >/dev/null 2>&1; then
    TOOK=ui
    PINEAPPLE_PINEAPD_STOP >/dev/null 2>&1
else
    TOOK=service
    # (the web interface of firmware 1.x; later ones have these two only if
    # something has installed them)
    "$INITD/php8-fpm" stop 2>/dev/null
    "$INITD/nginx" stop 2>/dev/null
    "$INITD/pineapplepager" stop 2>/dev/null
    "$INITD/pineapd" stop 2>/dev/null
fi
sleep 0.5
[ "${LIGHT:-$BRIGHT}" -lt "$BRIGHT" ] 2>/dev/null && { echo "$BRIGHT" > "$BACKLIGHT"; } 2>/dev/null
# <<< from here on the Pager gets them back however this ends <<<

ARGS=()
[ -e fpslog ] && ARGS+=(--fpslog "$GAME_LOG.fps")
[ -e classic ] && ARGS+=(--draw direct)
"$ENGINE" "${ARGS[@]}" >"$GAME_LOG" 2>&1
RC=$?
[ -e fpslog ] && mv "$GAME_LOG.fps" fps.log 2>/dev/null

HOW=$TOOK
restore
if [ $RC != 0 ]; then
    LOG red "Redneck stopped (exit $RC): $(tail -n 1 "$GAME_LOG")"
fi
if [ "$HOW" = service ]; then
    LOG "Redneck exited. Press any button..."
    WAIT_FOR_INPUT >/dev/null 2>&1
fi
