# Missing polygons when the heap sits below 4 GB (#23)

**Symptom.** On one Windows 11 machine every fighter, stage and 3D menu model was missing. The 2D backdrops, sprites
and HUD were drawn. It happened with Direct3D 11 and OpenGL, on AMD and NVIDIA.

**Root cause.** The attached log holds 20,714 lines of one message, for example:
`G_VTX(f3dex2) skipped: unresolved addr=0x6a1af480 (raw w1=0x30452f)`. The address differs from the raw word, so the
token had been resolved. `gfx_vtx_addr_is_unresolved` (libultraship `src/fast/interpreter.cpp`) then rejected it because
it treated every 64-bit address below 4 GB as an N64 leftover. On that machine the 16 MB scene arena was allocated around
`0x6a000000`. Windows can do that when high-entropy ASLR is off; the reporter's setting was not checked. The Switch and
the PS5 hit the same cutoff before and had their own exception.

**Fix.** `Fast::ClassifyLowAddress` (`src/fast/low_address.h`) splits low addresses in two:

- Up to `0x0FFFFFFF`, the N64 segmented range: still rejected unless it is module data or a registered range.
- From there to 4 GB: accepted when the vertices are in readable memory, rejected when they are not mapped.

The Switch and PS5 exception is covered by the same rule, because their readability probe always accepts.

**Source parity.** This is host pointer handling. The N64 has no counterpart, and no game rule changes.

**Validation.** Linux, offscreen, VS Mario against Kirby on Dream Land, frame 450. A preloaded `malloc` placed the scene
arena at `0x6a000000`. Before the fix: 39,370 skipped loads and the reported picture. After: none, and the frame is
pixel-identical to a run with the normal heap. The normal heap run did not change either. Unit test in
`tests/dl_ranges`. Not run on Windows.
