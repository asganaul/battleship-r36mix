#!/bin/bash
# BattleShip Remix (Smash Remix 2.0.1 port) - launcher for ArkOS/dArkOSRE/PortMaster
# Place this .sh in the Ports scripts folder and the "battleship-remix/" folder next to it
# (or keep both inside the same port directory, depending on your CFW layout).


if [ -n "${PORTMASTER_PATH:-}" ]; then
  # PortMaster layout
  controlfolder="${PORTMASTER_PATH}/PortMaster"
  [ -f "${controlfolder}/control.txt" ] && source "${controlfolder}/control.txt"
  GAMEDIR="${PORTDIR:-$(dirname "$0")}/battleship-remix"
else
  # Standalone / direct launch
  GAMEDIR="$(cd "$(dirname "$0")" && pwd)/battleship-remix"
fi

cd "$GAMEDIR" || exit 1

# Portable home/save/config location (libultraship checks SHIP_HOME on Linux)
export SHIP_HOME="$GAMEDIR/home"
export HOME="$SHIP_HOME"
export XDG_DATA_HOME="$SHIP_HOME/.local/share"
export XDG_CONFIG_HOME="$SHIP_HOME/.config"
mkdir -p "$SHIP_HOME" "$XDG_DATA_HOME" "$XDG_CONFIG_HOME"

# Logs: one numbered file per launch (never append to a previous run),
# keep only the newest 5 so the SD card does not fill up.
LOGS_DIR="$GAMEDIR/logs"
mkdir -p "$LOGS_DIR"

last_num=0
for f in "$LOGS_DIR"/log_[0-9]*.txt; do
  [ -f "$f" ] || continue
  n=${f##*/log_}
  n=${n%.txt}
  n=$((10#$n))
  [ "$n" -gt "$last_num" ] && last_num=$n
done
export LOG_FILE="$LOGS_DIR/log_$(printf '%03d' "$((last_num + 1))").txt"

keep_from=$((last_num - 4))
[ "$keep_from" -lt 1 ] && keep_from=1
for f in "$LOGS_DIR"/log_[0-9]*.txt; do
  [ -f "$f" ] || continue
  n=${f##*/log_}
  n=${n%.txt}
  n=$((10#$n))
  [ "$n" -lt "$keep_from" ] && rm -f "$f"
done

# SDL / controller
export SDL_GAMECONTROLLERCONFIG_FILE="$GAMEDIR/gamecontrollerdb.txt"
export SDL_GAMECONTROLLERDB_FILE="$GAMEDIR/gamecontrollerdb.txt"
# Do not force SDL_VIDEODRIVER / SDL_AUDIODRIVER: ArkOS/dArkOSRE sets the
# correct KMSDRM/Mali/ALSA values for the RK3326. Override externally if needed.

# Use the system libs provided by the device. Never shadow device
# SDL2/GLES2/system libs: on FAT/exFAT SD cards a symlink can be copied as a
# 0-byte file, which breaks dynamic loading with "file too short".
# Only add libs/ to LD_LIBRARY_PATH if real non-empty .so files are placed there.
LIBDIR="$GAMEDIR/libs"
has_libs=0
for f in "$LIBDIR"/*.so*; do
  if [ -f "$f" ] && [ -s "$f" ]; then
    has_libs=1
    break
  fi
done
if [ "$has_libs" -eq 1 ]; then
  export LD_LIBRARY_PATH="$LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

echo "=== BattleShip Remix launcher $(date) ===" > "$LOG_FILE"
echo "GAMEDIR=$GAMEDIR" >> "$LOG_FILE"
echo "SHIP_HOME=$SHIP_HOME" >> "$LOG_FILE"
echo "LD_LIBRARY_PATH=${LD_LIBRARY_PATH:-}" >> "$LOG_FILE"
echo "DISPLAY=${DISPLAY:-}" >> "$LOG_FILE"
echo "SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-}" >> "$LOG_FILE"

./BattleShip-Remix >> "$LOG_FILE" 2>&1
rc=$?
# Convenience: log.txt always holds the most recent run; numbered logs keep history.
cp -f "$LOG_FILE" "$GAMEDIR/log.txt"
exit "$rc"
