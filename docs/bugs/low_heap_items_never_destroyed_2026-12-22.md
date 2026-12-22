# Exploded bombs and expired hammers stay when the heap sits below 4 GB (#25)

**Symptom.** On one Windows machine a bomb of Link kept hurting whoever touched the spot after it had exploded, and a
hammer never ran out. The graphics settings made no difference.

**Root cause.** The attached log has 489 lines `itMainDestroyItem SUSPECT gobj=00000000672BB8D0 (low addr) — bailing`.
`itMainDestroyItem` (`decomp/src/it/itmain.c`) refused to destroy any item whose address was below 4 GB. The machine is
in the same situation as in [low_heap_vertices](low_heap_vertices_2026-12-22.md) (#23): its scene arena is there.

- Bomb: `itLinkBombExplodeProcUpdate` asks for the destruction once, on its sixth frame. When it was refused the hidden
  bomb stayed with its attack active (state 3, 5% damage, radius 0), so a fighter touching the point was hit.
- Hammer: `ftHammerUpdateStats` asks again on every frame once the timer is 0, and was refused every time.
- Every other item that goes through this function was affected too.

The check dated from [item_arrow_gobj_implicit_int](item_arrow_gobj_implicit_int_2026-04-20.md), where a truncated
pointer looked like a low address. That cause was fixed in April and `-Werror=implicit-function-declaration` keeps it
from coming back.

**Fix.** The two address checks in `itMainDestroyItem` are gone; the NULL and freed-object checks stay. The warning in
`gcEndProcessAll` (`src/sys/objhelper.c`), which never blocked anything but wrote 684 lines in that log, now starts at
the N64 segment range (`0x10000000`). No other 4 GB cutoff that rejects a pointer was found in `decomp/src`, `port` or
the interpreter.

**Source parity.** The original `0x801728D4` has no such check, Smash Remix 2.0.1 does not patch it, and the bomb and
hammer code already matched. This removes a port-only difference. Nothing goes in `deviations.md`.

**Validation.** Linux, offscreen, with a preloaded `malloc` that places every block of 32 KB or more below 4 GB.
The control is the same run with the normal heap.

| Run | Before, low heap | After, low heap | Control |
|---|---|---|---|
| Fighter crosses the spot of an exploded bomb (6 variants: Mario or Kirby, 3 paths) | 6 of 6 take 5% | 0 of 6 | 0 of 6 |
| CPU Link and Mario, hammers only, 3500 frames | 2698 refused destructions | 0, 19 items destroyed | 19 items destroyed |

After the fix the captured frames of the low heap runs are pixel-identical to the control, also in a four-CPU match with
every item on. Not run on Windows.
