# Freezes while a texture pack loads (#26)

**Symptom.** Windows 10, Intel Arc B580, Direct3D 11, texture pack on: freezes of 100 to 1000 ms when something new shows
up. The reporter saw none in a second playthrough with the pack off.

**What the log shows.** 55 frames took more than 100 ms, 24.0 s in total. In 53 of them most of the time (23.4 s) was the
decode of pack textures. 34 frames decoded a single texture: median 442 ms, at most 980 ms. Shaders took 36 ms in all.

**Root cause.** `HiResPack::Lookup` decoded a PNG that was not in the cache inside the frame. The preload stops when the
cache (512 MB by default) is full, and a 4096x4096 texture takes 64 MB of it, so a heavy pack mostly stays out. The size of
the reporter's textures is inferred from the decode times, the log does not have it.

**Fix.** `Lookup` queues the texture for two decode threads (`port/hires/HiResDecodeQueue.{h,cpp}`) and the original one is
drawn. The renderer marks that cache entry (`gfx_hires_mark_pending`). At the start of a later frame
`ssb64_hires_begin_frame` moves the finished textures to the cache and drops only the marked entries
(`gfx_hires_invalidate_pending`), so the next draw picks the pack's version. At most 16 MB, or one larger texture, is
released per frame, because the upload to the GPU still happens on the render thread.

**What changes on screen.** The original texture shows until the decode ends. Pieces of one background can change at
different moments. A texture evicted from both caches shows the original again when it returns. A larger "Decoded Cache
Budget" makes both rarer.

**Log.** `slow frame 4 scene 22 took 235.4 ms (shaders +0 0.0 ms, pack queued +50, uploaded 384.0 MB)`

**Source parity.** Port-only feature. With the pack off, 5 screenshots of a VS match are identical to the previous build.

**Validation.** Linux, offscreen, software OpenGL, VS match with a synthetic pack of 140 textures, 25 of them 4096x4096:

| Frame | Before | After |
|---|---|---|
| 4 (match load) | 7145 ms | 235 ms |
| 94 | 940 ms | under 100 ms |
| 187 | 338 ms | under 100 ms |
| 258 | 332 ms | under 100 ms |
| 394 | 894 ms | under 100 ms |

The final image equals the previous build's (frame 890). Also run: the pack as a `.zip` with a broken PNG, a 16 MB cache,
the character select into a match, and quitting while textures decode. Unit tests:
`cmake --build <build> --target run_hires_tests`, also clean under ThreadSanitizer.

**Not tested.** Windows and Direct3D 11, macOS, Android, Switch and PS5. The upload of a very large texture can still
take part of a frame.
