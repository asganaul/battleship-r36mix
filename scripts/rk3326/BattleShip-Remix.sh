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
  case "$n" in
    *[!0-9]*|'') continue ;;
  esac
  n=$((10#$n))
  [ "$n" -gt "$last_num" ] && last_num=$n
done
export LOG_FILE="$LOGS_DIR/log_$(printf '%03d' "$((last_num + 1))").txt"
# Route port/first-run logs into the same rotated log file (the port also
# writes a persistent copy under $SHIP_HOME/.local/share/BattleShip/ssb64.log).
export SSB64_LOG_PATH="$LOG_FILE"

keep_from=$((last_num - 4))
[ "$keep_from" -lt 1 ] && keep_from=1
for f in "$LOGS_DIR"/log_[0-9]*.txt; do
  [ -f "$f" ] || continue
  n=${f##*/log_}
  n=${n%.txt}
  case "$n" in
    *[!0-9]*|'') continue ;;
  esac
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

TTY_NOTICE=""
if [ -w /dev/tty1 ]; then
  TTY_NOTICE="/dev/tty1"
elif [ -w /dev/console ]; then
  TTY_NOTICE="/dev/console"
fi

notice() {
  echo "$1" >> "$LOG_FILE"
  if [ -n "$TTY_NOTICE" ]; then
    echo "$1" > "$TTY_NOTICE" 2>/dev/null || true
  fi
}

# ---- v0.2: safe on-device .o2r extraction (before launching the game) ----
RECIPE_HASH="a1b04b121a55192184ea1073bf8fbd119f8413e8"
# Canonical location is GAMEDIR root. C++/LUS may also use $SHIP_HOME (app data).
# Detect both; never create conflicting duplicates.
O2R_FILE="$GAMEDIR/BattleShip-Remix.o2r"
RECIPE_FILE="$GAMEDIR/BattleShip-Remix.o2r.recipe"
O2R_FILE_HOME="$SHIP_HOME/BattleShip-Remix.o2r"
RECIPE_FILE_HOME="$SHIP_HOME/BattleShip-Remix.o2r.recipe"
TORCH_BIN="$GAMEDIR/torch"
ASSET_CONFIG="$GAMEDIR/config.yml"
ASSET_YAMLS="$GAMEDIR/yamls/remix"

find_rom() {
  for ext in z64 n64 v64; do
    if [ -f "$GAMEDIR/baserom.remix.$ext" ]; then
      echo "$GAMEDIR/baserom.remix.$ext"
      return 0
    fi
  done
  return 1
}

have_space_for_extract() {
  # Need ~800MB free for torch peak RSS/output on the same filesystem as GAMEDIR.
  avail_kb=$(df -Pk "$GAMEDIR" 2>/dev/null | awk 'NR==2 {print $4}')
  case "$avail_kb" in
    ''|*[!0-9]*) return 0 ;; # unknown: don't block, torch will fail clearly if needed
  esac
  [ "$avail_kb" -ge 819200 ]
}

recipe_matches_file() {
  _rf="$1"
  [ -f "$_rf" ] || return 1
  current=$(tr -d '\r\n' < "$_rf" 2>/dev/null || true)
  [ "$current" = "$RECIPE_HASH" ]
}

o2r_present() {
  [ -f "$O2R_FILE" ] || [ -f "$O2R_FILE_HOME" ]
}

o2r_recipe_ok_anywhere() {
  if [ -f "$O2R_FILE" ] && recipe_matches_file "$RECIPE_FILE"; then return 0; fi
  if [ -f "$O2R_FILE_HOME" ] && recipe_matches_file "$RECIPE_FILE_HOME"; then return 0; fi
  return 1
}

ROM_FILE=$(find_rom || true)

if o2r_present; then
  if o2r_recipe_ok_anywhere; then
    echo "o2r present with matching recipe; skipping extraction" >> "$LOG_FILE"
    # Keep both lookup locations populated when one side is already valid.
    # Do not overwrite an existing file on the other side (could differ).
    if [ -f "$O2R_FILE" ] && [ ! -f "$O2R_FILE_HOME" ]; then
      mkdir -p "$SHIP_HOME"
      cp -f "$O2R_FILE" "$O2R_FILE_HOME"
      [ -f "$RECIPE_FILE" ] && cp -f "$RECIPE_FILE" "$RECIPE_FILE_HOME" || true
      echo "copied root o2r/recipe to SHIP_HOME for C++ lookup" >> "$LOG_FILE"
    elif [ -f "$O2R_FILE_HOME" ] && [ ! -f "$O2R_FILE" ]; then
      cp -f "$O2R_FILE_HOME" "$O2R_FILE"
      [ -f "$RECIPE_FILE_HOME" ] && cp -f "$RECIPE_FILE_HOME" "$RECIPE_FILE" || true
      echo "copied SHIP_HOME o2r/recipe to GAMEDIR root for launcher/visibility" >> "$LOG_FILE"
    fi
  elif [ -n "$ROM_FILE" ]; then
    echo "o2r present but recipe missing/mismatch; keeping existing o2r (no destructive re-extract)" >> "$LOG_FILE"
    echo "existing recipe (root): $(tr -d '\r\n' < "$RECIPE_FILE" 2>/dev/null || echo '(none)')" >> "$LOG_FILE"
    echo "existing recipe (home): $(tr -d '\r\n' < "$RECIPE_FILE_HOME" 2>/dev/null || echo '(none)')" >> "$LOG_FILE"
    echo "expected recipe: $RECIPE_HASH" >> "$LOG_FILE"
  else
    echo "o2r present (no ROM, recipe not checked for re-extract); keeping existing o2r" >> "$LOG_FILE"
  fi
elif [ -n "$ROM_FILE" ]; then
  echo "No BattleShip-Remix.o2r found; ROM detected: $ROM_FILE" >> "$LOG_FILE"
  if [ ! -x "$TORCH_BIN" ]; then
    notice "ERROR: missing executable torch sidecar ($TORCH_BIN). Cannot extract on-device."
  elif [ ! -f "$ASSET_CONFIG" ] || [ ! -d "$ASSET_YAMLS" ]; then
    notice "ERROR: missing config.yml or yamls/remix/. Cannot extract on-device."
  elif ! have_space_for_extract; then
    notice "ERROR: not enough free space for on-device extraction (need ~800MB)."
  else
    notice "Extracting assets from ROM on-device (first run). This can take 3-6 minutes..."
    WORK_DIR="$GAMEDIR/.torch-work"
    rm -rf "$WORK_DIR"
    mkdir -p "$WORK_DIR"
    cp -f "$ASSET_CONFIG" "$WORK_DIR/config.yml"
    cp -a "$GAMEDIR/yamls" "$WORK_DIR/yamls"
    # torch writes torch.hash.yml etc. in the working tree; run from work dir.
    (
      cd "$WORK_DIR" || exit 1
      "$TORCH_BIN" o2r "$ROM_FILE" -s "$WORK_DIR" -d "$WORK_DIR"
    ) >> "$LOG_FILE" 2>&1
    torch_rc=$?
    echo "torch exit code: $torch_rc" >> "$LOG_FILE"
    OUT_O2R=""
    if [ -f "$WORK_DIR/BattleShip-Remix.o2r" ]; then
      OUT_O2R="$WORK_DIR/BattleShip-Remix.o2r"
    elif [ -f "$WORK_DIR/BattleShip.o2r" ]; then
      OUT_O2R="$WORK_DIR/BattleShip.o2r"
    fi
    if [ "$torch_rc" -eq 0 ] && [ -n "$OUT_O2R" ] && [ -s "$OUT_O2R" ]; then
      mv -f "$OUT_O2R" "$O2R_FILE"
      printf '%s\n' "$RECIPE_HASH" > "$RECIPE_FILE"
      # Also place a copy in $SHIP_HOME for the C++/LUS app-data lookup path.
      # Do not remove either copy; keep them identical.
      if [ "$SHIP_HOME" != "$GAMEDIR" ]; then
        mkdir -p "$SHIP_HOME"
        cp -f "$O2R_FILE" "$O2R_FILE_HOME"
        printf '%s\n' "$RECIPE_HASH" > "$RECIPE_FILE_HOME"
      fi
      sync 2>/dev/null || true
      notice "Asset extraction completed: BattleShip-Remix.o2r ready."
    else
      notice "ERROR: on-device extraction failed (rc=$torch_rc). See $LOG_FILE."
      # Keep any previous valid o2r untouched; only clean temp work.
    fi
    rm -rf "$WORK_DIR"
  fi
else
  echo "No BattleShip-Remix.o2r and no baserom.remix.z64/n64/v64 found; launching as-is" >> "$LOG_FILE"
fi

# ---- v0.2: clean exit hotkey (Start+Select held ~2s) ----
GAME_PID=""
WATCHER_PID=""

cleanup_children() {
  # Called on launcher exit. Stop watcher first, then reap game if still around.
  if [ -n "$WATCHER_PID" ] && kill -0 "$WATCHER_PID" 2>/dev/null; then
    kill "$WATCHER_PID" 2>/dev/null || true
    wait "$WATCHER_PID" 2>/dev/null || true
  fi
  WATCHER_PID=""
}

forward_signal_and_exit() {
  sig=$1
  echo "launcher received $sig; forwarding to game pid=${GAME_PID:-}" >> "$LOG_FILE"
  if [ -n "$GAME_PID" ] && kill -0 "$GAME_PID" 2>/dev/null; then
    kill -TERM "$GAME_PID" 2>/dev/null || true
    sleep 2
    kill -KILL "$GAME_PID" 2>/dev/null || true
  fi
  cleanup_children
  exit 0
}
trap cleanup_children EXIT
trap 'forward_signal_and_exit INT' INT
trap 'forward_signal_and_exit TERM' TERM

start_exit_watcher() {
  # Read-only watcher: never grabs devices. Uses python3 when available.
  if command -v python3 >/dev/null 2>&1; then
    python3 - "$GAME_PID" "$LOG_FILE" <<'PY' &
import errno, glob, os, selectors, signal, struct, time, sys

game_pid = int(sys.argv[1])
log_file = sys.argv[2]
HOLD_SEC = 2.0

def log(msg):
    try:
        with open(log_file, 'a', encoding='utf-8', errors='ignore') as f:
            f.write(msg + '\n')
    except Exception:
        pass

EV_KEY = 1
SELECT_CODES = {314, 0x13a}
START_CODES = {315, 0x13b}
# Common handheld variants (some kernels map menu buttons differently).
SELECT_CODES.update({704, 709, 278, 0x2c0, 0x2c1})
START_CODES.update({705, 708, 279, 0x2c2, 0x2c3})

JS_EVENT_FMT = 'IhBB'
JS_EVENT_SIZE = struct.calcsize(JS_EVENT_FMT)
JS_EVENT_BUTTON = 0x01
JS_EVENT_INIT = 0x80
JS_SELECT_NUMS = {6, 8, 10, 12}
JS_START_NUMS = {7, 9, 11, 13}

sel = selectors.DefaultSelector()
opened = []

def open_inputs():
    paths = sorted(glob.glob('/dev/input/event*')) + sorted(glob.glob('/dev/input/js*'))
    for p in paths:
        try:
            fd = os.open(p, os.O_RDONLY | os.O_NONBLOCK)
        except OSError:
            continue
        kind = 'event' if '/event' in p else 'js'
        opened.append((fd, p, kind))
        sel.register(fd, selectors.EVENT_READ, (p, kind))
    return len(opened)

def read_events(fd, kind):
    out = []
    try:
        data = os.read(fd, 4096)
    except (BlockingIOError, OSError):
        return out
    if not data:
        return out
    if kind == 'js':
        for off in range(0, len(data) - JS_EVENT_SIZE + 1, JS_EVENT_SIZE):
            _time, value, etype, number = struct.unpack_from(JS_EVENT_FMT, data, off)
            etype &= ~JS_EVENT_INIT
            if etype == JS_EVENT_BUTTON:
                out.append(('js', number, 1 if value else 0))
        return out
    fmt = size = None
    if len(data) % 24 == 0:
        fmt, size = 'qqHHi', 24
    elif len(data) % 16 == 0:
        fmt, size = 'iiHHi', 16
    else:
        return out
    for off in range(0, len(data) - size + 1, size):
        _sec, _usec, etype, code, value = struct.unpack_from(fmt, data, off)
        if etype == EV_KEY:
            out.append(('ev', code, 1 if value else 0))
    return out

count = open_inputs()
log(f"exit-watcher: started pid={os.getpid()} game_pid={game_pid} inputs={count}")
if count == 0:
    log("exit-watcher: no /dev/input/event* or js* readable; hotkey disabled")
    sys.exit(0)

select_pressed = False
start_pressed = False
combo_since = None
triggered = False

def check_combo():
    global combo_since, triggered
    now = time.monotonic()
    if select_pressed and start_pressed:
        if combo_since is None:
            combo_since = now
            log("exit-watcher: Start+Select pressed; holding for 2s")
        elif (not triggered) and (now - combo_since) >= HOLD_SEC:
            triggered = True
            log("exit-watcher: Start+Select held 2s -> terminating game")
            def kill_tree(sig):
                try:
                    kids = []
                    for name in os.listdir('/proc'):
                        if not name.isdigit():
                            continue
                        try:
                            with open(f'/proc/{name}/stat', 'r') as sf:
                                parts = sf.read().rsplit(')', 1)[-1].split()
                            ppid = int(parts[1])
                        except Exception:
                            continue
                        if ppid == game_pid:
                            kids.append(int(name))
                    for k in kids:
                        try:
                            os.kill(k, sig)
                        except Exception:
                            pass
                except Exception:
                    pass
                try:
                    os.kill(game_pid, sig)
                except ProcessLookupError:
                    return False
                except Exception as e:
                    log(f"exit-watcher: signal {sig} failed: {e}")
                return True

            kill_tree(signal.SIGTERM)
            deadline = time.time() + 3.0
            while time.time() < deadline:
                try:
                    os.kill(game_pid, 0)
                except ProcessLookupError:
                    return True
                time.sleep(0.2)
            kill_tree(signal.SIGKILL)
            log("exit-watcher: sent SIGKILL after timeout")
            return True
    else:
        if combo_since is not None:
            log("exit-watcher: combo released/cancelled")
        combo_since = None
    return False

while True:
    try:
        os.kill(game_pid, 0)
    except ProcessLookupError:
        log("exit-watcher: game process exited; watcher stopping")
        break
    events = sel.select(timeout=0.25)
    acted = False
    for key, _mask in events:
        src, kind = key.data
        for ekind, code, pressed in read_events(key.fd, kind):
            if ekind == 'ev':
                if code in SELECT_CODES:
                    select_pressed = bool(pressed)
                    log(f"exit-watcher: evdev {src} select code={code} pressed={int(pressed)}")
                elif code in START_CODES:
                    start_pressed = bool(pressed)
                    log(f"exit-watcher: evdev {src} start code={code} pressed={int(pressed)}")
            else:
                if code in JS_SELECT_NUMS:
                    select_pressed = bool(pressed)
                    log(f"exit-watcher: js {src} select btn={code} pressed={int(pressed)}")
                elif code in JS_START_NUMS:
                    start_pressed = bool(pressed)
                    log(f"exit-watcher: js {src} start btn={code} pressed={int(pressed)}")
            if check_combo():
                acted = True
                break
        if acted:
            break
    if acted:
        time.sleep(0.5)
        break
    check_combo()
PY
    WATCHER_PID=$!
    echo "exit-watcher: python3 backend pid=$WATCHER_PID" >> "$LOG_FILE"
  else
    # Fallback: read js devices with hexdump (8-byte struct). Read-only.
    (
      combo_since=0
      select_pressed=0
      start_pressed=0
      while kill -0 "$GAME_PID" 2>/dev/null; do
        found=0
        for js in /dev/input/js*; do
          [ -r "$js" ] || continue
          found=1
          line=$(timeout 1 hexdump -n 8 -e '1/4 "%u " 1/2 "%d " 1/1 "%u " 1/1 "%u\n"' "$js" 2>/dev/null || true)
          [ -n "$line" ] || continue
          set -- $line
          _time=$1; value=$2; type=$3; number=$4
          type=$((type & 127))
          [ "$type" -eq 1 ] || continue
          pressed=0
          [ "$value" -ne 0 ] && pressed=1
          case "$number" in
            6|8|10|12) select_pressed=$pressed; echo "exit-watcher: js $js select btn=$number pressed=$pressed" >> "$LOG_FILE" ;;
            7|9|11|13) start_pressed=$pressed; echo "exit-watcher: js $js start btn=$number pressed=$pressed" >> "$LOG_FILE" ;;
            *) continue ;;
          esac
          now=$(date +%s)
          if [ "$select_pressed" -eq 1 ] && [ "$start_pressed" -eq 1 ]; then
            if [ "$combo_since" -eq 0 ]; then
              combo_since=$now
              echo "exit-watcher: Start+Select pressed; holding for 2s" >> "$LOG_FILE"
            elif [ $((now - combo_since)) -ge 2 ]; then
              echo "exit-watcher: Start+Select held 2s -> terminating game" >> "$LOG_FILE"
              kill -TERM "$GAME_PID" 2>/dev/null || true
              sleep 3
              kill -KILL "$GAME_PID" 2>/dev/null || true
              exit 0
            fi
          else
            combo_since=0
          fi
        done
        if [ "$found" -eq 0 ]; then
          echo "exit-watcher: no /dev/input/js* readable; hotkey disabled" >> "$LOG_FILE"
          exit 0
        fi
      done
    ) &
    WATCHER_PID=$!
    echo "exit-watcher: hexdump/js backend pid=$WATCHER_PID" >> "$LOG_FILE"
  fi
}

# Launch game in background so the watcher can monitor input.
./BattleShip-Remix >> "$LOG_FILE" 2>&1 &
GAME_PID=$!
echo "game pid: $GAME_PID" >> "$LOG_FILE"

start_exit_watcher

wait "$GAME_PID"
rc=$?
echo "game exit code: $rc" >> "$LOG_FILE"

cleanup_children
trap - EXIT INT TERM

# Convenience: log.txt always holds the most recent run; numbered logs keep history.
cp -f "$LOG_FILE" "$GAMEDIR/log.txt"
exit "$rc"
