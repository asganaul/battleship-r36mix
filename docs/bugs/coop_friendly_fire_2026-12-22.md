# Classic Co-op partners hit each other with friendly fire off (#24)

**Symptom.** With Co-op Friendly Fire off, the two players still damaged each other on every battle stage.

**Root cause.** `sc1PGameSetupStageAll` copies the team attack flag of the stage table. The co-op override that followed it
was deleted by decomp `ec9cb6cfe` (CPU co-op partners), which reused its `#ifdef` block. Only the Bonus stages still read
the setting.

**Source comparison.** The vanilla table (`dSC1PGameComputerDesc`) turns team attack on for every stage except Mario Bros.
and Giant Donkey Kong, the two with CPU allies. Smash Remix 2.0.1 hooks the same store (`SinglePlayerModes.asm`
`_team_attack`, 0x8018D690): Multi-Man and Cruel force it off, Bonus 3 forces it on, the other modes keep the table.
Neither has a second player in 1P, so the co-op rule is a port extension.

**Fix.** `sc1PCoopRulesTeamAttack` (`sc/sc1pmode/sc1pcooprules.c`): in a co-op run the setting decides, otherwise the table
does. The Remix mode setups still run after it. The flag covers every team, so with the setting off the enemies of one
team cannot hit each other either, as in the original co-op design (`docs/1p_game_coop.md`).

**Validation.** Linux, offscreen. Stage 0, Mario smashing toward a human Fox partner: 17 damage before the fix with the
setting on or off; after it, 17 with the setting on and none with it off. The flag was read under gdb after the stage
setup:

| Run | Stages | Team attack |
|---|---|---|
| Co-op, setting off | 0, 1, 4, 6, 8, 12, 13 | 0 |
| Co-op, setting on | 0, 1, 4, 6, 8, 12, 13 | 1 |
| Solo | 0, 13 / 4 | 1 / 0 (table) |
| Solo Multi-Man, Cruel / Bonus 3 | 12 / 11 | 0 / 1 (asm) |

Challenger duels (stages 14 to 17) use the same line but cannot be started directly, so they were not run.
Unit test in `tests/remix/test_1p_coop_rules.c`.
