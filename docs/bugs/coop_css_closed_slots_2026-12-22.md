# Closed slots 3 and 4 opened on the co-op character select, and the announcer said "Mario"

**Report.** Owner, on the Switch: in 1P Game Co-op the character select let players 3 and 4 in, although the run takes one
ally. Adding one made the announcer say "Mario" with no fighter picked.

**Root cause.** Slots 3 and 4 are closed by design in the co-op and in the 12-Character Battle. The check sat only in
`mnPlayersVSUpdatePlayerKind`, but `mnPlayersVSCheckPlayerKindSelect` writes the new `pkind` before it calls that function. The
button therefore turned a closed slot into HMN or CPU and skipped the code that gives a CPU its random fighter. With `fkind`
still `nFTKindNull` (0x1C, NONE), the announcer table of Remix returns FGM 0x1F3, the same as Mario's. Controllers 3 and 4 also
kept a working cursor.

**Source comparison.** Smash Remix 2.0.1, `TwelveCharBattle.asm`: `ignore_ports_3_and_4_` (0x8013A2E0) marks the two ports as
unplugged, `skip_rendering_panels_3_and_4_` skips `InitSlot(2)`, `InitSlot(3)` and the buttons of the two panels
(`_button_interaction`, 0x801367B4). The port hid the panels but left the buttons and cursors active, so the 12-Character Battle
had the same bug: the 2P button, which sits in the place of the fourth panel, also opened the hidden slot 4 and played "Mario".
The co-op has no counterpart in Remix or in the original game.

Checked against the original code: the hook at 0x801367B4 returns the presses of the first two panels only, as the port now does.
The third hook of that scope (0x801396B8) limits the token overlap loop to two players; the port needs no change there, because a
closed slot has no fighter and no placed token. In the Option block of the 1P screen, Remix patches only the title
(`SinglePlayerMenus.asm`, 0x801343DC), and the co-op uses the title it keeps for the normal 1P Game. The code outside
`#ifdef PORT` in `mnplayersvs.c` did not change.

**Fix.** One rule, `mnPlayersVSIsSlotClosed`, now covers both screens: the buttons of a closed slot do nothing, its controller
counts as unplugged and its panel is hidden. The co-op screen also stopped looking like a VS match: it shows two panels next to
the title and the Level and Stock options of the 1P character select (`mnplayerscoop.c`, see
[1p_game_coop](../1p_game_coop.md)).

**Validation.** Linux, offscreen, through the 1P menu. The owner also validated the new build on a Switch.

| Check | Before | After |
|---|---|---|
| Co-op, A where the 3P button was | slot 3 opens, FGM 499 | nothing |
| Co-op, controllers 3 and 4 | working cursors | no cursor, no effect |
| 12-Character Battle, A on the 2P button | FGM 499 besides the fighter's name | the fighter's name only |
| VS, 3P button | HMN, CPU, NA | same, same sounds in the same order |

Co-op runs with two humans, with a CPU ally and with one player reached the first stage with the right fighters. Level and Stock stop
at both ends. Unit tests in `tests/remix/test_1p_coop_rules.c`.

**Follow-up.** The fix above broke hold B on controllers 3 and 4 in the 12-Character Battle: the cursor of each controller runs
that check, and closed slots no longer have one. Remix unplugs the ports too and gives them their own routine,
`check_p3_and_p4_back_` (`TwelveCharBattle.asm` 3727), which the comparison above missed. The port now has it as
`mnPlayersVSTwelveCBCheckClosedPortsBack`, with the same 45 frames. In the co-op, which has no original, controllers 3 and 4 do
not go back. Linux, offscreen: holding B on controller 3 stayed on the screen before and returns to the VS menu now, as does
controller 4; 30 frames do nothing; A on both controllers still does nothing; controller 1 and plain VS are unchanged. Unit
tests in `tests/remix/test_twelvecb_rules.c`.
