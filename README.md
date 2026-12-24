<p align="center">
  <img src="assets/SmashRemix.png" alt="Smash Remix" width="720">
</p>

# BattleShip-Remix (R36S / R36H / RK3326)

> [!WARNING]
> **This is a community handheld port of [BattleShip-Remix](https://github.com/lucasliet/BattleShip-remix) for Linux ARM64 devices (RK3326).**
> It is not made, endorsed, or supported by the BattleShip author, the BattleShip-Remix maintainer, the Smash Remix team, or the Harbour Masters.
> Please **do not** open issues on their repositories for problems encountered on handheld devices.

Native **ARM64 (Linux / GLES2 / SDL2)** port of **Smash Remix 2.0.1** built on top of `lucasliet/BattleShip-remix`, packaged for **R36S / R36H** and compatible RK3326 handhelds running **dArkOSRE** or **ArkOS** via `ports/` (PortMaster layout).

---

## Status (v0.1-alpha)

- **Tested hardware:** R36S (RK3326, 1 GB RAM, 640×480) on **dArkOSRE** (`Debian 13 Trixie`, `glibc 2.41`).
- **Binary:** Native `aarch64` Release build (stripped ~12 MB), linked against `glibc <= 2.41` (`GLIBC_2.38` max in direct symbols) with `USE_OPENGLES=ON`, `DISABLE_SCRIPTING=ON`, `LUS_GCADAPTER=OFF`, and `LUS_ENABLE_POSTPROCESS_TRANSPILER=OFF`.
- **In-game:** Boots to title, menus, and gameplay with working SDL2 controller detection and stable 1000-frame blocks under 50 ms frame time.
- **Known issues:**
  - Occasional audio crackling during asset loading (PulseAudio warning `/run/user/1000//pulse` + load spikes).
  - Brief frame hitches on first-time shader compilation / `lbReloc` loads.
  - One non-fatal `RelocPointerTable` warning seen on `objanim.c:311`.

---

## No Copyrighted Assets Included

**No Nintendo assets, ROMs, or extracted `.o2r` game archives are included in this repository or in releases.**
You must supply your own legal copy of **Super Smash Bros. (NTSC-U v1.0)** patched to **Smash Remix 2.0.1** to extract the assets on a PC first.

| File | ROM | SHA-1 | MD5 |
|------|-----|-------|-----|
| `baserom.remix.z64` | Smash Remix 2.0.1 (`SMASH REMIX`, `NALE`) | `13716381ed5e29be2606e0f4724b18fd00789d04` | `2b2d6b295106c54216b7fc7a2f14346e` |

The base ROM is **Super Smash Bros. NTSC-U v1.0** (`NALE`, SHA-1 `e2929e10fccc0aa84e5776227e798abc07cedabf`, MD5 `f7c52568a31aadf26e14dc2b6416b2ed`).

---

## Installation (R36S / R36H)

1. Download or build the port package (`BattleShip-Remix.sh` + `battleship-remix/`).
2. Place your extracted **`BattleShip-Remix.o2r`** and **`f3d.o2r`** (from a desktop build of the same repo) inside `battleship-remix/`.
3. Copy the files into your console's `ports/` directory on the SD card:

```text
/roms/ports/   (or EASYROMS/ports/)
├── BattleShip-Remix.sh
└── battleship-remix/
    ├── BattleShip-Remix
    ├── BattleShip-Remix.o2r     (supplied by you)
    ├── f3d.o2r                  (supplied by you)
    ├── config.yml
    ├── gamecontrollerdb.txt
    ├── assets/
    │   └── custom/fonts/
    ├── libs/                    (empty by default on dArkOSRE)
    ├── home/                    (created automatically: config & saves)
    └── logs/                    (created automatically: log_001.txt ... max 5)
```

4. Make sure `BattleShip-Remix.sh` and `BattleShip-Remix` have execute permissions (`chmod +x`) if your filesystem requires it.
5. **Important (exFAT / Windows):** Avoid dragging-and-dropping Linux symlinks to exFAT SD cards, as Windows can flatten them into `0-byte` files. On dArkOSRE (Debian 13 Trixie), `libs/` is intentionally left empty so the game uses the console's native `SDL2` (KMSDRM/Mali) and system libraries.
6. Refresh your **Ports** list in EmulationStation and launch **BattleShip-Remix**.

---

## Controls & Tips

- Controls are handled natively via **SDL2** using the bundled `gamecontrollerdb.txt`.
- Save files, settings, and runtime config are stored portably inside `battleship-remix/home/`.
- Keep hi-res texture packs disabled on RK3326 handhelds to stay within 1 GB of RAM.
- Check `battleship-remix/log.txt` (mirror of the latest run) or `battleship-remix/logs/log_NNN.txt` when troubleshooting.

---

## Building From Source (Cross-Compile ARM64)

This port is cross-compiled against a **Debian 13 (Trixie) ARM64 sysroot** (`glibc 2.41`) to match dArkOSRE without hitting `GLIBC_2.43` mismatches from newer host distros.

```bash
cmake -B build-arm64-trixie -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/rk3326-aarch64.cmake \
  -DRK3326_SYSROOT=/path/to/sysroot-arm64-trixie \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_SKIP_RPATH=ON \
  -DSSB64_VERSION=remix \
  -DUSE_OPENGLES=ON \
  -DDISABLE_SCRIPTING=ON \
  -DLUS_GCADAPTER=OFF \
  -DLUS_ENABLE_POSTPROCESS_TRANSPILER=OFF \
  -DBUILD_CROWD_CONTROL=OFF

cmake --build build-arm64-trixie -j$(nproc)
aarch64-linux-gnu-strip -o dist/battleship-remix/BattleShip-Remix build-arm64-trixie/BattleShip-Remix
```

- Copy `BattleShip-Remix.o2r` and `f3d.o2r` from your desktop build into `dist/battleship-remix/` so you don't need to re-extract the ROM during cross-compilation.
- For full upstream desktop/Switch/Android/PS5 instructions, see [`docs/remix/build_and_roms.md`](docs/remix/build_and_roms.md) and [`BUILDING.md`](BUILDING.md).

---

## Roadmap (Next Steps)

- Eliminate audio crackling during loading (investigate ALSA backend / larger SDL audio buffer and silence PulseAudio runtime warnings).
- Smooth out frame hitches on shader compilation and `lbReloc` loads.
- Investigate `RelocPointerTable: invalid/stale token` warning (`objanim.c:311`).
- Finalize `gptokeyb` / control presets for single-stick and dual-stick RK3326 handhelds.

---

## Credits & License

- **Linux handheld port (R36S / R36H, ArkOS / dArkOSRE):** [asganaul](https://github.com/asganaul)
- **BattleShip-Remix fork:** [lucasliet/BattleShip-remix](https://github.com/lucasliet/BattleShip-remix)
- **BattleShip port:** [JRickey/BattleShip](https://github.com/JRickey/BattleShip)
- **Smash Remix:** [JSsixtyfour/smashremix](https://github.com/JSsixtyfour/smashremix)
- **Decompilation:** [VetriTheRetri/ssb-decomp-re](https://github.com/VetriTheRetri/ssb-decomp-re)
- **Runtime & Asset Pipeline:** [libultraship](https://github.com/Kenix3/libultraship) (MIT), [Torch](https://github.com/HarbourMasters/Torch) (MIT)
- **Fonts & Controller DB:** Montserrat / Inconsolata (SIL OFL 1.1), [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) (zlib)
- **Game assets & trademarks:** © Nintendo / HAL Laboratory (not included or endorsed).

Port-specific source code is released under the [MIT License](LICENSE). See [`LICENSE`](LICENSE) for full submodule and third-party license details.