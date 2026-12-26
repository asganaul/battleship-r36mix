# BattleShip Remix (R36S/R36H / ArkOS-dArkOSRE) - staging notes (v0.1-alpha)

## What this folder is
- `BattleShip-Remix.sh`: launcher script (Ports/PortMaster style); canonical source in the repo is `scripts/rk3326/BattleShip-Remix.sh`, copied here for deployment
- `battleship-remix/`: game payload folder (generated locally, never committed)

## Files already staged
- `battleship-remix/BattleShip-Remix` (aarch64, stripped, linked against Debian 13 Trixie arm64 / glibc 2.41)
- `battleship-remix/f3d.o2r` (Fast3D shaders; no ROM-derived data)
- `battleship-remix/config.yml` + `battleship-remix/yamls/remix/` (asset recipe for on-device extraction)
- `battleship-remix/torch` (AArch64 sidecar extractor, glibc <= 2.41) for on-device first-run extraction
- `battleship-remix/gamecontrollerdb.txt`
- `battleship-remix/assets/custom/fonts/*`
- `battleship-remix/libs/` (empty: dArkOSRE provides every NEEDED library; no `.so` bundled)

**Not included (never shipped):** `baserom.remix.z64`, `BattleShip-Remix.o2r`, saves/config/home, logs.

## Libraries requested by the binary (readelf -d NEEDED)
- libSDL2-2.0.so.0
- libGLESv2.so.2
- libzip.so.5
- libtinyxml2.so.11
- libspdlog.so.1.15
- libfmt.so.10
- libudev.so.1
- libstdc++.so.6, libm.so.6, libgcc_s.so.1, libc.so.6, ld-linux-aarch64.so.1 (system)

## Important before testing on device
1. NO `.so` files are bundled at all: the binary uses the device's SDL2, GLESv2 and system libs directly. A previous staging copy had `libSDL2-2.0.so.0` as a 0-byte file (symlink flattened on SD copy), causing `error while loading shared libraries: .../libSDL2-2.0.so.0: file too short`.
2. The launcher only adds `libs/` to `LD_LIBRARY_PATH` when it contains non-empty `.so` files (currently it does not, so no `LD_LIBRARY_PATH` is set and no SD-card symlink issues exist).
3. `libzip.so.5` additionally needs `libbz2.so.1.0`, `liblzma.so.5`, `libzstd.so.1`, `libcrypto.so.3` and `libz.so.1` from the device.
4. Binary symbol audit: max `GLIBC_2.38` required directly (no `GLIBC_2.42+`); every `NEEDED` library requires at most `GLIBC_2.41`, matching dArkOSRE (Debian 13 Trixie, glibc 2.41). The earlier Ubuntu 26.04 build failed on device with `GLIBC_2.43 not found` from `libm.so.6` (`atan2f/sqrtf/acosf@GLIBC_2.43`). ArkOS/dArkOSRE images with glibc < 2.38 would still fail; check `ldd --version` on the console.
5. The game writes saves/config under `SHIP_HOME` (set by launcher to `battleship-remix/home/`).
6. Logs are written to `battleship-remix/logs/log_NNN.txt` (one numbered file per launch, newest 5 kept). `battleship-remix/log.txt` mirrors the most recent numbered log.
7. The launcher exports `SSB64_LOG_PATH` to the same rotated log so the port's first-run/extraction log lands in `logs/log_NNN.txt` (and a persistent copy still exists under `$SHIP_HOME/.local/share/BattleShip/ssb64.log`).
8. Asset recipe hash (this build): `a1b04b121a55192184ea1073bf8fbd119f8413e8`. If a matching `BattleShip-Remix.o2r` is already present, keep it; when re-extracting on-device the sidecar writes `BattleShip-Remix.o2r.recipe` with this hash.

## Suggested device layout (adjust to your CFW)
- /roms/ports/BattleShip-Remix.sh
- /roms/ports/battleship-remix/ (this folder)

(PortMaster layouts vary; some use /roms/ports/<name>/ + a .sh in ports root.)

## Quick 640x480 / 1GB RAM notes
- RK3326 panels are commonly 640x480; start windowed/fullscreen as device expects (SDL defaults usually OK).
- Keep postprocess/shaders off (already built with transpiler off) and scripting/GC adapter off.
- If performance/memory is tight: disable hi-res texture packs, keep audio defaults, avoid heavy mods.
- There is no pre-generated "shipofharkinian.json" equivalent in this repo; libultraship config is generated at runtime under SHIP_HOME.
- Optional env vars to try in the launcher if needed: SDL_VIDEODRIVER, SDL_AUDIODRIVER, SDL_RENDER_DRIVER, and forcing fullscreen via in-game menu once config is created.

## Copy to SD without truncating symlinks / files
From WSL (with the SD mounted, e.g. at `/mnt/d` or `/media/<user>/<card>`), remove the old port folder first and copy with `cp -a`, then verify sizes:

```bash
rm -rf /roms/ports/battleship-remix /roms/ports/BattleShip-Remix.sh
cp -a dist/BattleShip-Remix.sh dist/battleship-remix /roms/ports/
find /roms/ports/battleship-remix/libs -type f -printf '%f %s bytes\n'
```

Do not use Windows Explorer / drag-and-drop for `libs/` if the card is FAT/exFAT: it can turn symlinks into 0-byte files. `cp -a` from Linux dereferences nothing (there are no symlinks left in `dist/`), so sizes are preserved.

## Device validation (v0.1-alpha)
- Verified on a real R36S with dArkOSRE (Debian 13 Trixie arm64, glibc 2.41): reaches in-game, detects controls, and holds full 1000-frame blocks with 0 slow frames (>50 ms).
- Known limitations (tracked in the root `README.md` roadmap): PulseAudio warning `Failed to create secure directory (/run/user/1000//pulse)` with audio crackling on loads (try ALSA or a larger audio buffer), micro-stutters during asset loads / `lbReloc` / shader compilation, hitlag / slow hit animations, and a one-off `RelocPointerTable: invalid/stale token 0x09F80000 (objanim.c:311)`.

## Not included / still needed
- No ROM is bundled (and must not be). To generate assets on-device, place your own `baserom.remix.z64` (Smash Remix 2.0.1, SHA-1 `13716381ed5e29be2606e0f4724b18fd00789d04`) in `battleship-remix/` and launch once; the sidecar `torch` extracts `BattleShip-Remix.o2r` (estimated ~3?6 min on RK3326, ~580 MB peak RSS ? keep the console otherwise idle). You can also pre-extract on PC and copy `BattleShip-Remix.o2r` + `BattleShip-Remix.o2r.recipe` into `battleship-remix/`.
- Clean install on a virgin card and R36H validation are still pending.
