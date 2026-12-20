# Disable Tap Jump blocked CPU recovery (#20)

The CPU sends stick-up input to spend an aerial jump during recovery. The common,
running and multi-jump checks read the saved preference by slot even when the
fighter was computer-controlled. Improved AI still used those checks.

Each check now applies the preference only to a human-controlled fighter. The
saved value survives a change of controller. Button jumps and the Remix D-pad
rules are unchanged.

The command tests cover P2 changing from human to CPU and back, and P1 with
the option off. On macOS, two 2,100-frame Dream Land runs with level 10 CPUs
(Kirby, Bowser, Wario and Ganondorf) and Disable Tap Jump on all four slots
recorded zero ordinary aerial jumps before the fix and eight after it. Bowser
began recovery at tick 1355, jumped at 1486 and recovered at 1630.
