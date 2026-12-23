# Short freezes when the log is written on the game thread (#26)

**Symptom.** Windows 10, Intel Arc B580, Direct3D 11, texture pack on: short freezes of 100 to 1000 ms that become
rarer while playing.

**What the log shows.** 63 frames took more than 100 ms. They fall into two groups:

- After frame 32000, 19 of 27 are exact multiples of 60. By chance it would be about one in 60.
- The earlier ones mostly come with a new scene, menu or opening shot, and do not return on the second visit.

**Root cause of the first group.** Every 60 frames `PortPushFrame` (`port/gameloop.cpp`) flushed `ssb64.log` on the game
thread. It is the only work found with that period. If the disk stalls, the frame waits for it. Why that disk stalls is
not known.

**Fix.** `port_log` only appends to a memory buffer and a background thread writes it about once a second
(`port/port_log_writer.{h,cpp}`). Closing the log, the Windows crash handlers and `port_exit_process` write what is left,
with a bounded wait. A crash can still lose up to the last second, as before. The Switch, PS5 and UWP builds keep the
direct write.

**The second group** had another cause, fixed in
[hires_pack_decode_stutter](hires_pack_decode_stutter_2026-12-23.md). At this point it looked like first-use work, either shader compilation or a pack texture the preload
had not decoded, and the attached log cannot tell which. The `slow frame` line of `BattleShip-Remix.log` then reported
both (the pack fields changed with that fix):

`slow frame 503 scene 22 took 407.8 ms (shaders +0 0.0 ms, pack textures +0 0.0 ms)`

**Source parity.** Host file handling only. No game rule changes.

**Validation.** Linux, offscreen, 900 frames of a VS match with every write to `ssb64.log` delayed by 150 ms: 13 slow
frames before, one at each multiple of 60 from 180 to 900, and none after, with the same log content. A forced crash
still writes its backtrace. Unit tests: `cmake --build <build> --target run_port_log_tests`. On the
reporter's Windows PC the next log (123000 frames) has 55 frames over 100 ms and none is a multiple of 60.
