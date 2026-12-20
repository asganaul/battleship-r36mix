# Disable Tap Jump blocked CPU recovery (#20)

The original recovery path in `ftcomputer.c` sends `nFTComputerInputMoveAutoStickTiltHiReleaseZ`
to spend an aerial jump. Disable Tap Jump is an optional human control setting
added by the port, off by default for each slot (`port/enhancements/TapJump.cpp`).
The common, running and multi-jump checks used to read the saved preference
even when the CPU controlled the slot. Improved AI still used those checks.

Restricting the preference to human-controlled fighters restores the original
CPU recovery behavior. The saved value survives a change of controller.
Button jumps and the Remix D-pad rules are unchanged.

The command tests cover P2 changing from human to CPU and back, and P1 with
the option off. On macOS, two 2,100-frame Dream Land runs with level 10 CPUs
(Kirby, Bowser, Wario and Ganondorf) and Disable Tap Jump on all four slots
recorded zero ordinary aerial jumps before the fix and eight after it. Bowser
began recovery at tick 1355, jumped at 1486 and recovered at 1630.
