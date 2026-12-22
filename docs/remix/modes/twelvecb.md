# 12-Character Battle

Remix VS mode 1 (`MNREMIX_VSMODE_TWELVE_CB`, VS menu page 2): a 1 v 1 battle played over many games, where each player has 12 characters with stocks
that last across the games. Asm source: `TwelveCharBattle.asm` (in `.toolchain/pkgs/smashremix-src/src`, about 5450 lines), with its hooks in
`VsRemixMenu.asm`, `CharacterSelect.asm` (about 60 `twelve_cb_flag` sites), `Render.asm`, `GameEnd.asm`, `Pause.asm`, `StockMode.asm`, `DKMode.asm` and
`CharacterSelectDebugMenu.asm`.
Port code: `decomp/src/gm/gmremixtwelvecb.c` (state tied to the match), `gmremixtwelvecbrules.c` (pure rules), `gmremixtwelvecbhud.c` (CSS and results
text), `decomp/src/mn/mnplayers/mnremixtwelvecblayout.c`, `mnremixtwelvecbcustom.c`, `mnremixtwelvecbcustomlegend.c`, `mnremixtwelvecbstockmanual.c`
(CSS), the 12CB branches in `mnplayers/mnplayersvs.c`, `decomp/src/if/ifremixgentlemensreset.c` (pause reset), `gm/gmremixgameend.c`.
Tests: `tests/remix/test_twelvecb_rules.c`, `test_twelvecb_layout.c`, `test_twelvecb_custom.c`, `test_twelvecb_modes_rules.c`, `test_stockmode_rules.c`;
`cmake --build build --target run_remix_mode_tests`. Shared plumbing: [`../modes_base.md`](../modes_base.md).

## How the Remix does it

### Rules

- Two players only (ports 1 and 2; 3 and 4 are forced N/A and their panels hidden; the 2P panel is moved with 19 `change_2p_panel_position_` hooks).
  `before_css_setup_` forces free-for-all, stock rule, `Global.vs.stocks` = the saved value (default 3, 0-based, so 4 stocks) and no time.
- Each player has a pool of 12 characters x (stocks + 1) stocks (48 by default, `config.pX.stocks_remaining`). The CSS shows 24 portraits in 3 rows of 8:
  player 1 owns the four left columns and player 2 the four right ones, so every character is shown twice and each player has 12 portraits of his own.
  A game is played with the character on the portrait each token picked; each portrait keeps its own stock count in `stocks_by_portrait_id[24]`
  (one table for both players).
- Start of a game (`game_setup_`): the status becomes STARTED, `current_game` advances and a record per player is written: character, starting stocks,
  ending stocks (0xFF = none left), portrait, was-random flag. The starting stocks of a game (`set_initial_stock_count_`, shared hook with Stock Mode) are:
  the portrait's stocks for the first game of that portrait, otherwise the winner's ending stocks of the last game when any are left.
- Each KO (`update_stocks_remaining_`, only on the battle screen) takes one stock out of the player's pool and out of the portrait that lost it; when a
  pool reaches 0 the battle is COMPLETE. A portrait with no stocks is defeated: it cannot be picked again and the CSS draws it dark with the defeated
  pose (`defeated_action_override_`, DownStandU with the per-character `defeated_array`). The winner of a game keeps his portrait until it loses a
  stock (`prevent_defeated_char_select_`, `get_last_match_portrait_and_stocks_`); both only test "not started", so the lock also holds on the CSS
  after the battle is COMPLETE.
- Best character (`set_best_characters_`, run at each CSS entry): per player the character with the most TKOs for, the ones with fewer TKOs against
  winning a tie. Shown as "Best Character" and "TKOs".
- Stock count changes on the CSS (`handle_stock_count_change_`) restart every portrait and both pools, up to 99, and are locked with FGM ILLEGAL after
  the battle started.
- Gentlemen's reset (`gentlemens_reset_`, pause): the combo A + B + Z + R only makes a request ("Game reset requested by P1/P2.", "If accepted, stock
  counts will be reset.", Accept / Decline with button textures) and hands the pause to the opponent; accepting takes the game back (every stock lost
  in that game returns to the pools and portraits, the record is cleared and `current_game` goes back one); START declines.
- Salty runback is disabled in this mode (`GameEnd.asm`); with the skip results toggle the end goes to the CSS, otherwise to the results screen. The
  results header shows "12-Char. Battle" and "Game N" (`update_css_header_`), the winner's crown (file 0x22) sits on the side of the player with stocks.
- Announcer: FGM 1016 on CSS entry; a COMPLETE battle announces the winner instead ("Player 1/2" FGM 503/504 and WINS 533 at frame 0x34).

### Character sets and Custom

Each player has a character set: Default (`u`), Japanese (`j`), Polygon (`pv`), Remix (`r`), and Custom (`p1`, `p2`), all with 24 slots. D-pad up
cycles the preset (or copies the opponent's set when held 60 frames), Z / R cycle the character under the token (first press at once, then every
8 frames after a 30 frame delay), L sets all portraits to the character, D-pad down randomises. Layout: portrait 32 x 32 at a 30 unit step, sliding in from
the left or right.

### Text and sprites

All text is drawn with `Render.draw_string`: "Stocks Remaining" and the two pools (player 1 `0xB00000FF`, player 2 `0x4040C0FF`), "Character Set" and the set
names, "Best Character" with name and TKOs (name squeezed to 72 wide), "Game N", the reset request and the D-pad legends (": Presets", ": Random",
": Copy", ": Set All"). Buttons, arrows, the crown, the defeated marks and the portrait variant indicators are textures from files 0x24, 0xC5, 0x22 and the
Remix files `File.CHARACTER_PORTRAITS` (0xA05) and `File.CSS_IMAGES` (0xA06).

## How the port does it

| Asm | Port |
|---|---|
| `before_css_setup_`, `force_ffa_and_stock_`, `leave_css_setup_`, `start_match_setup_` | the 12CB profile (stock rule, FFA, 3 stocks, no goal) in `gmremixmodecss.c`; `gmRemixModeLeaveCSS` only stores the stocks like the asm, so leaving the CSS with B keeps the battle (status, defeated portraits, pools, best characters) until the RESET button (`gmRemixTwelveCBReset` from `handle_reset_`) |
| `game_setup_` | `gmRemixTwelveCBBeginMatch` (`gmremixtwelvecb.c`, called before the fighters are made in `scVSBattleStartBattle`): portraits of both players, `gmRemixTwelveCBStartGame` (record), starting stocks; a COMPLETE battle starts over |
| `set_initial_stock_count_` | `gmRemixTwelveCBGetStocks`, used by `gmRemixStockModeBeginMatch` |
| `update_stocks_remaining_` | `gmRemixTwelveCBOnKo` (`ftCommonDeadUpdateScore`, after the stock was taken) -> `gmRemixTwelveCBRecordKo` (pool, portrait, COMPLETE); outside the mode `gmRemixStockModeOnKo` (same place) stores the stock count the port is left with for Stock Mode Last (`gmremixstockmode.c`, Stamina out-of-stock keeps -1, only on the VS battle scene) |
| `set_best_characters_` | `gmRemixTwelveCBCalculateBest`; shown by `gmRemixTwelveCBHudDrawCSS/DrawResults` (`gmremixtwelvecbhud.c`) through `remix_hud_text` |
| layout, sets, hit test, slide-in | `mnremixtwelvecblayout.c` (`mnRemixTwelveCBLayoutFkind/CellX/CellY/StartX/NextX`, slot at a point: the raw token position, as `CharacterSelect.asm` `get_character_id_` 509-521 hands it over), portraits built by `mnPlayersVSMakeTwelveCBPortrait` in `mnplayersvs.c` |
| Custom set | `mnremixtwelvecbcustom.c` (cycle, apply all, preset, copy, randomise, repeat timer, D-pad up timer) driven by `mnPlayersVSTwelveCBApplyCustomInput`; legend in `mnremixtwelvecbcustomlegend.c` |
| Manual stock mode in the panels | `mnremixtwelvecbstockmanual.c` (blinking arrows, D-pad icon; the arrows also serve the Stock Mode Manual of the plain VS screen, `panel.md`) and `gmRemixTwelveCBCanEditStocks` / `StepStocks`; the stock icon next to the count is prepared with `ifCommonPlayerStockPrepareSprite` like the battle HUD |
| `ignore_ports_3_and_4_`, `skip_rendering_panels_3_and_4_`, `change_2p_panel_position_` | ports 3-4 N/A, unplugged and hidden (`mnPlayersVSIsSlotClosed`, `mnPlayersVSHideClosedSlots`), `mnPlayersVSGetPanelIndex` at the 19 sites |
| `check_p3_and_p4_back_` | `mnPlayersVSTwelveCBCheckClosedPortsBack` (`mnplayersvs.c`) with the pure `gmRemixTwelveCBStepBackHold`: holding B for 45 frames on port 3 or 4 returns to the VS menu |
| `setup_ports_and_characters_` | `mnPlayersVSTwelveCBSetupPort` and `mnPlayersVSTwelveCBFixCostume` in `mnPlayersVSInitPlayer` (`mnplayersvs.c`) with the pure `gmRemixTwelveCBSetupPort` (`gmremixtwelvecbrules.c`): on CSS re-entry the winner of the last game comes back on the character and portrait he won with, a defeated CPU keeps its token, a defeated human keeps his character only while the port has a portrait of it with stocks (else no character), a character the port's set does not hold clears the slot to a human with no character, and a costume past the fighter's last one goes back to 0; a resolved Random does not come back as the Random token unless the set still holds an unplayed "?" for it (the fighter it rolled is written on its portrait) |
| `prevent_defeated_char_select_` | `mnPlayersVSTwelveCBIsSlotSelectable` with `gmRemixTwelveCBGetWinnerPortrait` (STARTED and COMPLETE alike), applied to the A press in `mnPlayersVSSelectFighter` (denied sound); the hover still previews the fighter; defeated portraits get the dark overlay and marks (`mnPlayersVSMakeTwelveCBDefeatedMarks`) |
| `defeated_action_override_` (12CB branch) | `ftRemixTwelveCBDefeatedSwapMotion` (`ftremixtwelvecbdefeated.c`, called from `ftMainSetStatus` after the Classic Sonic swap): on the VS CSS the fighter of a defeated character gets the `defeated_array` row of its fighter kind (DownStandU animation file, the moveset of texture/model changes and `FSM = 0`, flags) resolved from the RAM image (`REMIX_SYM_TwelveCharBattle__defeated_array`); `mnPlayersVSUpdateFighter` tells it which port shows a defeated character (`ftRemixTwelveCBDefeatedSetPose`) |
| `prevent_token_pickup_` | `gmRemixTwelveCBTokenIsFree` at the top of `mnPlayersVSSetCursorGrab`: once the battle started, the token of a CPU that ended the last game with stocks left cannot be picked up (denied sound) |
| `treat_selected_defeated_chars_as_unselected_` | `gmRemixTwelveCBCheckSlot` (`mnPlayersVSGetReadyPlayerCount`) with `gmRemixTwelveCBSlotMayStart`: a defeated character or an empty pool of the player blocks the start, so after a COMPLETE battle START stays blocked until RESET |
| `update_portrait_id_table_` -> `DKMode._check_portraits` | `mnRemixTwelveCBDKModeUpdate` (`mnremixtwelvecbdkmode.c`) after every Custom set edit in `mnPlayersVSTwelveCBUpdateCustom`, with the letter masks D, K and L in `mnremixtwelvecbdkmoderules.c`; it calls `ftRemixDKModeSetMode` (1 DK Mode, 2 Lanky Mode) |
| `handle_stock_count_change_`, `handle_stock_change_fgm_` | `gmRemixTwelveCBTrySetStocks` and the stock arrows in `mnplayersvs.c` (denied sound FGM 165 once started) |
| `handle_custom_presses_` | `mnPlayersVSTwelveCBApplyCustomInput` |
| `gentlemens_reset_` | `ifRemixGentlemensResetHandleCombo/Update` (`ifremixgentlemensreset.c`, hooks in `ifcommon.c`) and `gmRemixTwelveCBUndoCurrentGame`; `_pause_press_check` is `gmRemixTwelveCBGetPausePortCount` in `ifCommonBattleGoUpdateInterface`: only the START of ports 1 and 2 pauses a 12-Character Battle, so a third or fourth controller can neither pause nor ask for the reset |
| `update_css_header_`, `update_announcer_on_entry_` | header offset `0x2048` and FGM 1016 in `mnremixcssmoderules.c`; "Game N" in the results text; a COMPLETE battle plays "Player 1/2" (FGM 503/504, `mnRemixCssModeAnnounce`) and "Wins" (FGM 533) on frame 0x34 of the CSS (`mnRemixCssModeAnnounceWins`, called from `mnPlayersVSFuncRun`) |
| GameEnd salty runback off | `gmRemixGameEndSelectScene` (`gmremixgameend.c`) skips the runback when `gmRemixTwelveCBIsActive` |

`gmRemixTwelveCBPortraitOf(fkind)` is the last-resort mapping from a fighter to a portrait slot (the 12 original fighters in 0..11, any other by number in
12..23); the CSS reports the real slot through `gmRemixTwelveCBSetCssPortrait`, and the match prefers the slot the fighter holds in the layout of the
player's character set.

### DK Mode and Lanky Mode

The 24 portraits of the Custom set of each player read as a 3 x 8 grid (both halves of a row repeat the same four characters). A letter is drawn by the portraits that
show the character of the first portrait; every other portrait must show another character. Player 2 spelling a K with player 1 spelling a D turns DK Mode on (big heads and
arms through `ftRemixDKModeResizeHead`), with an L it turns Lanky Mode on (small heads); anything else turns the mode off. The check runs after every Custom edit (cycle, set all,
random, preset, copy). `SSB64_DK_MODE=1|2` still sets the mode without the CSS.

### Deviations from the asm

- **Records.** The asm keeps 24 game records per player, which a long battle can overrun (each game defeats one portrait of the loser, so up to 47
  games); the port keeps 48 (`GMREMIX_TWELVECB_GAMES`).
- **Defeated pose scripts.** The moveset rows of `defeated_array` are read from the RAM image as words in native order (the same words the asm interprets), so
  the polygon rows reuse the animation of the matching vanilla fighter exactly as the asm does; the figatree overflow log of `ftMainSetStatus` reports a row whose
  animation is larger than the fighter's heap.
- **Entry state of a resolved Random.** The asm clears the Random character of a port when the 12CB select re-opens (its character id is not in the set tables); the port
  does the same through the same validity rule instead of restoring the Random bookend. With the Random entry in the Custom set the rule finds a portrait only when another
  "?" is left, as in the asm.
- **Random portrait in the Custom set (done, G04-4).** `Training.entry_id_to_char_id` ends with the Random placeholder and the wrap bound of `check_input_` (4258-4262) is the
  table size, so Z/R reaches it from Poly Crash (R) and from Mario (Z), in both directions with the Sandbag skipped by doubling the step. The port appends `REMIX_ID_RANDOM` to
  the roster of `mnPlayersVSTwelveCBGetRosterCount` (the generated `remix_training_characters_data.inc` stays the Training list). The slot draws the "?" portrait
  (`kRemixCssPortraitOffset[0x1B]`, asm `portrait_offsets.RANDOM` 0x30208) and a token on it is the Random token of the plain VS select: the panel shows RANDOM, and
  `mnPlayersVSResolveRandomPlayer` (`mnPlayersVSSetSceneData`) rolls the fighter. That call also tells the match (`gmRemixTwelveCBSetCssRandom`, the asm `random_char_flag_vs`);
  `gmRemixTwelveCBBeginMatch` records it as `was_random` of the game (`game_setup_` 5295-5299) and `gmRemixTwelveCBRevealRandomPortraits` writes the rolled fighter on the
  portrait of the Custom set (`game_setup_` 5300-5322), so the slot shows the fighter from then on. `gmRemixTwelveCBUndoCurrentGame` (the `gentlemens_reset_` `_reset` branch, 3640-3695)
  and the RESET button (`gmRemixTwelveCBReset`, `handle_reset_` 2153-2185; the CSS rebuilds both halves) put the "?" back on the portraits of games that were random, through the pure
  `gmRemixTwelveCBCollectRandomPortraits` and `mnRemixTwelveCBCustomSetFkind`. A CSS re-entry after a taken-back game puts the token on the "?" again (the placeholder is in the set).
  L (set all) on a "?" copies it to all 12 slots and D-down never rolls it (see `deviations.md`). Tests: `testCycleReachesTheRandomEntryInBothDirections`,
  `testSetFkindWritesOnlyTheOwnTableAndRejectsInvalidArguments`, `testCollectRandomPortraits*`, `testUndoGameForgetsTheRandomFlagOfTheGame`.
- **Set change with a character chosen.** `update_character_set_` (redraw branch) looks the character under the token up again in the new set (random when none, with the announcer when no token is held) and rebuilds the panel fighter; the port does the same in `mnPlayersVSTwelveCBRefreshFighterAfterSetChange`. The portrait variant check of `portrait_change_` (a new portrait id updates the panel even for the same character, so the defeated pose follows) is `mnPlayersVSTwelveCBCheckPortraitChanged`; the J or E flag of the panel (`update_variant_indicators_`) is drawn by `mnPlayersVSRemixTwelveCBFlagFrameUpdate`; the set arrow zones are inclusive and the right one 33 wide (`mnRemixTwelveCBLayoutSetArrowAt`).
- **N64 heap.** No `custom_heap_address` reset or heap slot handling: the port loads files per kind on demand.
- **Text path.** All CSS and results text goes through `remix_hud_text` (the Remix Kabel font rebuilt from the user's .o2r); buttons, arrows and the
  crown are native sprites.

Audit ledger (every item closed): `docs/remix/patch_audit.md`, group g8.

## Tests and smoke recipes

- Shortcut: `SSB64_REMIX_MODE=12cb`. The log has `twelvecb: game N p1 fkind A stocks S pool P, p2 ...` at the start of a game and
  `twelvecb: port N KO, stocks left L, pool P, status S` per KO; `twelvecb: game taken back, ...` after an accepted reset.
- CSS and a game: `SSB64_REMIX_MODE=12cb .claude/skills/remix-smoke-tests/scripts/css.sh .claude/skills/remix-smoke-tests/inputs/css_pick_mario.txt tcb 900`
  (both ports pick Mario, START at 200, A on the stage select at 300). `SSB64_CSS_STOCKS=<n>` opens the CSS with n stocks (the value shown is n + 1).
- Direct match: `SSB64_REMIX_MODE=12cb SSB64_VS_STOCKS=2 .claude/skills/remix-smoke-tests/scripts/vs.sh 0,8 .claude/skills/remix-smoke-tests/inputs/walk_right.txt tcb_ko 2200`
  to reach a KO and the results with the pool record.
- DK Mode: `SSB64_REMIX_MODE=12cb`, hold the token over a portrait of the Custom set and edit portraits (Z / R, L, D-pad) to spell D (player 1) and K (player 2); a VS match
  after that shows big heads (the log has no line for it; check with a screenshot of the match).
- Check: after a game the winner's portrait stays selected, a defeated portrait cannot be picked, holding A + B + Z + R + START at the end does not start a
  salty runback, the pause reset asks the opponent first.
