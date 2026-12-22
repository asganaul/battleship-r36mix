/**
 * test_twelvecb_rules.c - unit tests of the 12-Character Battle rules (gm/gmremixtwelvecbrules.c).
 */

#include "test_check.h"

#include "gm/gmremixtwelvecbrules.h"

static void playGame(GMRemixTwelveCBState *state, int32_t fkind0, int32_t fkind1, int32_t portrait0, int32_t portrait1,
                     int32_t stocks0, int32_t stocks1)
{
    const int32_t fkinds[GMREMIX_TWELVECB_PLAYERS] = { fkind0, fkind1 };
    const int32_t stocks[GMREMIX_TWELVECB_PLAYERS] = { stocks0, stocks1 };
    const int32_t was_random[GMREMIX_TWELVECB_PLAYERS] = { 0, 0 };

    gmRemixTwelveCBSetNextPortrait(state, 0, portrait0);
    gmRemixTwelveCBSetNextPortrait(state, 1, portrait1);
    gmRemixTwelveCBStartGame(state, fkinds, stocks, was_random);
}

static void testInitGivesFourStocksToEveryCharacter(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);

    CHECK_EQ(GMREMIX_TWELVECB_STATUS_NOT_STARTED, state.status);
    CHECK_EQ(-1, state.current_game);
    CHECK_EQ(48, state.players[0].stocks_remaining);
    CHECK_EQ(48, state.players[1].stocks_remaining);
    CHECK_EQ(4, gmRemixTwelveCBGetPortraitStocks(&state, 0));
    CHECK_EQ(4, gmRemixTwelveCBGetPortraitStocks(&state, 23));
}

static void testUpdateStocksRestartsPoolsOnlyWhenChanged(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    gmRemixTwelveCBUpdateStocks(&state, 0);
    CHECK_EQ(12, state.players[0].stocks_remaining);
    CHECK_EQ(1, gmRemixTwelveCBGetPortraitStocks(&state, 7));

    state.players[0].stocks_remaining = 5;
    gmRemixTwelveCBUpdateStocks(&state, 0);
    CHECK_EQ(5, state.players[0].stocks_remaining);

    gmRemixTwelveCBUpdateStocks(&state, 98);
    CHECK_EQ(1188, state.players[0].stocks_remaining);
    CHECK_EQ(99, gmRemixTwelveCBGetPortraitStocks(&state, 0));
}

static void testPortraitOutOfRangeCountsAsDefeated(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);

    CHECK_EQ(0, gmRemixTwelveCBGetPortraitStocks(&state, -1));
    CHECK_EQ(0, gmRemixTwelveCBGetPortraitStocks(&state, GMREMIX_TWELVECB_PORTRAITS));
}

static void testFirstGameStartsWithThePortraitStocks(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    gmRemixTwelveCBSetNextPortrait(&state, 0, 4);
    gmRemixTwelveCBSetNextPortrait(&state, 1, 9);

    CHECK_EQ(3, gmRemixTwelveCBGetInitialStocks(&state, 0));
    CHECK_EQ(3, gmRemixTwelveCBGetInitialStocks(&state, 1));
}

static void testKoTakesOneStockFromThePoolAndThePortrait(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    playGame(&state, 1, 2, 0, 0, 3, 3);
    gmRemixTwelveCBRecordKo(&state, 1, 2);

    CHECK_EQ(GMREMIX_TWELVECB_STATUS_STARTED, state.status);
    CHECK_EQ(47, state.players[1].stocks_remaining);
    CHECK_EQ(48, state.players[0].stocks_remaining);
    CHECK_EQ(2, state.players[1].matches[0].stocks_end);
    CHECK_EQ(3, gmRemixTwelveCBGetPortraitStocks(&state, 0));
}

static void testBattleCompletesWhenThePoolIsEmpty(void)
{
    GMRemixTwelveCBState state;
    int32_t ko;

    gmRemixTwelveCBInit(&state);
    gmRemixTwelveCBUpdateStocks(&state, 0);
    playGame(&state, 1, 2, 0, 0, 0, 0);

    for (ko = 0; ko < 11; ko++)
    {
        gmRemixTwelveCBRecordKo(&state, 0, -1);
    }
    CHECK_EQ(GMREMIX_TWELVECB_STATUS_STARTED, state.status);

    gmRemixTwelveCBRecordKo(&state, 0, -1);
    CHECK_EQ(GMREMIX_TWELVECB_STATUS_COMPLETE, state.status);
    CHECK_EQ(0, state.players[0].stocks_remaining);

    gmRemixTwelveCBRecordKo(&state, 0, -1);
    CHECK_EQ(0, state.players[0].stocks_remaining);
}

static void testWinnerKeepsTheStocksOfThePreviousGame(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    playGame(&state, 1, 2, 0, 0, 3, 3);
    gmRemixTwelveCBRecordKo(&state, 1, 2);
    gmRemixTwelveCBRecordKo(&state, 1, 1);
    gmRemixTwelveCBRecordKo(&state, 1, 0);
    gmRemixTwelveCBRecordKo(&state, 1, -1);

    gmRemixTwelveCBSetNextPortrait(&state, 0, 0);
    gmRemixTwelveCBSetNextPortrait(&state, 1, 5);

    CHECK_EQ(3, gmRemixTwelveCBGetInitialStocks(&state, 0));
    CHECK_EQ(3, gmRemixTwelveCBGetInitialStocks(&state, 1));

    state.players[0].matches[0].stocks_end = 1;
    CHECK_EQ(1, gmRemixTwelveCBGetInitialStocks(&state, 0));
}

static void testLastStockLeftFallsBackToThePortraitStocks(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    playGame(&state, 1, 2, 0, 0, 3, 3);
    state.players[0].matches[0].stocks_end = 0;

    gmRemixTwelveCBSetNextPortrait(&state, 0, 2);

    CHECK_EQ(3, gmRemixTwelveCBGetInitialStocks(&state, 0));
}

static void testDefeatedPortraitIsNotReusedWithZeroStocks(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    playGame(&state, 1, 2, 0, 0, 3, 3);
    gmRemixTwelveCBRecordKo(&state, 1, 2);
    gmRemixTwelveCBRecordKo(&state, 1, 1);
    gmRemixTwelveCBRecordKo(&state, 1, 0);
    gmRemixTwelveCBRecordKo(&state, 1, -1);

    CHECK_EQ(0, gmRemixTwelveCBGetPortraitStocks(&state, 0));
    CHECK_EQ(4, gmRemixTwelveCBGetPortraitStocks(&state, 1));
}

static void testPortraitFollowsTheCharacterSet(void)
{
    CHECK_EQ(0, gmRemixTwelveCBPortraitOf(0));
    CHECK_EQ(11, gmRemixTwelveCBPortraitOf(11));
    CHECK_EQ(12, gmRemixTwelveCBPortraitOf(12));
    CHECK_EQ(13, gmRemixTwelveCBPortraitOf(25));
    CHECK_EQ(GMREMIX_TWELVECB_PORTRAITS - 1, gmRemixTwelveCBPortraitOf(GMREMIX_TWELVECB_PORTRAITS - 1 - 12 + 12 * 4));
    CHECK_TRUE(gmRemixTwelveCBPortraitOf(-5) < GMREMIX_TWELVECB_PORTRAITS);
}

static void testBestCharacterTakesTheMostStocksAndBreaksTiesByFewerLost(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    playGame(&state, 1, 2, 0, 0, 3, 3);
    state.players[0].matches[0].stocks_end = 3;
    state.players[1].matches[0].stocks_end = GMREMIX_TWELVECB_NO_STOCKS;

    playGame(&state, 1, 3, 0, 5, 3, 3);
    state.players[0].matches[1].stocks_end = 1;
    state.players[1].matches[1].stocks_end = GMREMIX_TWELVECB_NO_STOCKS;

    playGame(&state, 1, 2, 0, 1, 1, 3);
    state.players[0].matches[2].stocks_end = GMREMIX_TWELVECB_NO_STOCKS;
    state.players[1].matches[2].stocks_end = 2;

    gmRemixTwelveCBCalculateBest(&state);

    CHECK_EQ(1, state.players[0].best_fkind);
    CHECK_EQ(9, state.players[0].best_tkos_for);
    CHECK_EQ(4, state.players[0].best_tkos_against);
    CHECK_EQ(2, state.players[1].best_fkind);
    CHECK_EQ(2, state.players[1].best_tkos_for);
    CHECK_EQ(1, state.players[1].best_tkos_against);
}

static void testBestCharacterIsUnsetBeforeTheBattleStarts(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    gmRemixTwelveCBCalculateBest(&state);

    CHECK_EQ(GMREMIX_TWELVECB_NO_FKIND, state.players[0].best_fkind);
    CHECK_EQ(-1, state.players[0].best_tkos_for);
}

static void testGameRecordsStopAtTheLimitInsteadOfOverrunning(void)
{
    GMRemixTwelveCBState state;
    int32_t game;

    gmRemixTwelveCBInit(&state);
    for (game = 0; game < GMREMIX_TWELVECB_GAMES + 3; game++)
    {
        playGame(&state, 1, 2, 0, 0, 3, 3);
    }
    CHECK_EQ(GMREMIX_TWELVECB_GAMES - 1, state.current_game);

    gmRemixTwelveCBCalculateBest(&state);
    CHECK_EQ(1, state.players[0].best_fkind);
}

static void testWinnerMustKeepThePortraitHeWonWith(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    CHECK_EQ(-1, gmRemixTwelveCBGetWinnerPortraitOf(&state, 0));

    playGame(&state, 1, 2, 5, 9, 3, 3);
    gmRemixTwelveCBRecordKo(&state, 1, -1);

    CHECK_EQ(5, gmRemixTwelveCBGetWinnerPortraitOf(&state, 0));
    CHECK_EQ(-1, gmRemixTwelveCBGetWinnerPortraitOf(&state, 1));
    CHECK_EQ(-1, gmRemixTwelveCBGetWinnerPortraitOf(&state, 2));
}

/* TwelveCharBattle.asm 2897-2910 and 1317-1322 only test "not started": the lock also holds once the battle is complete. */
static void testWinnerKeepsHisPortraitOnceTheBattleIsOver(void)
{
    GMRemixTwelveCBState state;
    int32_t ko;

    gmRemixTwelveCBInit(&state);
    gmRemixTwelveCBUpdateStocks(&state, 0);
    playGame(&state, 1, 2, 5, 9, 0, 0);
    for (ko = 0; ko < 12; ko++)
    {
        gmRemixTwelveCBRecordKo(&state, 1, -1);
    }
    CHECK_EQ(GMREMIX_TWELVECB_STATUS_COMPLETE, state.status);
    CHECK_EQ(5, gmRemixTwelveCBGetWinnerPortraitOf(&state, 0));
    CHECK_EQ(-1, gmRemixTwelveCBGetWinnerPortraitOf(&state, 1));
}

static void testOnlyTheTwoPlayersMayPauseATwelveCharacterBattle(void)
{
    CHECK_EQ(2, gmRemixTwelveCBGetPausePortCount(1, 4));
    CHECK_EQ(4, gmRemixTwelveCBGetPausePortCount(0, 4));
}

static void testUndoGameReturnsTheStocksLostThisGame(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    playGame(&state, 1, 2, 5, 9, 3, 3);
    gmRemixTwelveCBRecordKo(&state, 0, 2);
    gmRemixTwelveCBRecordKo(&state, 0, 1);
    gmRemixTwelveCBRecordKo(&state, 1, 2);
    CHECK_EQ(46, state.players[0].stocks_remaining);
    CHECK_EQ(47, state.players[1].stocks_remaining);

    gmRemixTwelveCBUndoGame(&state);

    CHECK_EQ(48, state.players[0].stocks_remaining);
    CHECK_EQ(48, state.players[1].stocks_remaining);
    CHECK_EQ(3, state.stocks_by_portrait[5]);
    CHECK_EQ(3, state.stocks_by_portrait[9]);
    CHECK_EQ(GMREMIX_TWELVECB_STATUS_NOT_STARTED, state.status);
    CHECK_EQ(-1, state.current_game);
}

static void startRandomGame(GMRemixTwelveCBState *state, int32_t portrait0, int32_t portrait1, int32_t random0, int32_t random1)
{
    const int32_t fkinds[GMREMIX_TWELVECB_PLAYERS] = { 1, 2 };
    const int32_t stocks[GMREMIX_TWELVECB_PLAYERS] = { 3, 3 };
    const int32_t was_random[GMREMIX_TWELVECB_PLAYERS] = { random0, random1 };

    gmRemixTwelveCBSetNextPortrait(state, 0, portrait0);
    gmRemixTwelveCBSetNextPortrait(state, 1, portrait1);
    gmRemixTwelveCBStartGame(state, fkinds, stocks, was_random);
}

static void testCollectRandomPortraitsListsTheGamesStartedFromRandom(void)
{
    GMRemixTwelveCBState state;
    int32_t portraits[GMREMIX_TWELVECB_GAMES];

    gmRemixTwelveCBInit(&state);
    startRandomGame(&state, 1, 5, 1, 0);
    startRandomGame(&state, 2, 6, 0, 0);
    startRandomGame(&state, 3, 7, 1, 1);

    CHECK_EQ(2, gmRemixTwelveCBCollectRandomPortraits(&state, 0, 0, portraits));
    CHECK_EQ(1, portraits[0]);
    CHECK_EQ(3, portraits[1]);
    CHECK_EQ(1, gmRemixTwelveCBCollectRandomPortraits(&state, 1, 0, portraits));
    CHECK_EQ(7, portraits[0]);
    CHECK_EQ(1, gmRemixTwelveCBCollectRandomPortraits(&state, 0, state.current_game, portraits));
    CHECK_EQ(3, portraits[0]);
}

static void testCollectRandomPortraitsIsEmptyBeforeTheBattleStartsOrForABadPort(void)
{
    GMRemixTwelveCBState state;
    int32_t portraits[GMREMIX_TWELVECB_GAMES];

    gmRemixTwelveCBInit(&state);

    CHECK_EQ(0, gmRemixTwelveCBCollectRandomPortraits(&state, 0, 0, portraits));
    startRandomGame(&state, 1, 5, 1, 1);
    CHECK_EQ(0, gmRemixTwelveCBCollectRandomPortraits(&state, 2, 0, portraits));
}

static void testUndoGameForgetsTheRandomFlagOfTheGame(void)
{
    GMRemixTwelveCBState state;
    int32_t portraits[GMREMIX_TWELVECB_GAMES];

    gmRemixTwelveCBInit(&state);
    startRandomGame(&state, 1, 5, 1, 1);
    startRandomGame(&state, 2, 6, 0, 1);
    gmRemixTwelveCBUndoGame(&state);

    CHECK_EQ(1, gmRemixTwelveCBCollectRandomPortraits(&state, 0, 0, portraits));
    CHECK_EQ(0, state.players[0].matches[1].was_random);
    CHECK_EQ(0, state.players[1].matches[1].was_random);
}

static void testUndoGameCountsAPlayerThatLostEveryStock(void)
{
    GMRemixTwelveCBState state;
    gmRemixTwelveCBInit(&state);
    gmRemixTwelveCBUpdateStocks(&state, 1);
    playGame(&state, 1, 2, 5, 9, 1, 1);
    gmRemixTwelveCBRecordKo(&state, 1, 0);
    gmRemixTwelveCBRecordKo(&state, 1, -1);
    CHECK_EQ(22, state.players[1].stocks_remaining);

    gmRemixTwelveCBUndoGame(&state);

    CHECK_EQ(24, state.players[1].stocks_remaining);
    CHECK_EQ(1, state.stocks_by_portrait[9]);
}

static void testUndoGameKeepsTheEarlierGamesAndTheStatus(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    playGame(&state, 1, 2, 5, 9, 3, 3);
    gmRemixTwelveCBRecordKo(&state, 1, 2);
    playGame(&state, 1, 3, 5, 10, 3, 3);
    gmRemixTwelveCBRecordKo(&state, 1, 2);
    CHECK_EQ(1, state.current_game);

    gmRemixTwelveCBUndoGame(&state);

    CHECK_EQ(0, state.current_game);
    CHECK_EQ(GMREMIX_TWELVECB_STATUS_STARTED, state.status);
    CHECK_EQ(47, state.players[1].stocks_remaining);
    CHECK_EQ(2, state.stocks_by_portrait[9]);
    CHECK_EQ(3, state.stocks_by_portrait[10]);
    CHECK_EQ(5, state.players[0].matches[1].portrait);
    CHECK_EQ(10, state.players[1].matches[1].portrait);
}

static void testUndoGameBeforeAnyGameChangesNothing(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    gmRemixTwelveCBUndoGame(&state);

    CHECK_EQ(-1, state.current_game);
    CHECK_EQ(48, state.players[0].stocks_remaining);
    CHECK_EQ(GMREMIX_TWELVECB_STATUS_NOT_STARTED, state.status);
}

static void testResetPassesTheControlToAHumanOpponent(void)
{
    CHECK_EQ(1, gmRemixTwelveCBResetControllerPort(0, 1));
    CHECK_EQ(0, gmRemixTwelveCBResetControllerPort(1, 1));
    CHECK_EQ(0, gmRemixTwelveCBResetControllerPort(0, 0));
    CHECK_EQ(1, gmRemixTwelveCBResetControllerPort(1, 0));
}

static void testResetNamesTheRequestingPlayer(void)
{
    CHECK_EQ('1', gmRemixTwelveCBResetRequesterDigit(0));
    CHECK_EQ('2', gmRemixTwelveCBResetRequesterDigit(1));
}

static void testStepStocksMovesThePortraitAndThePool(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    CHECK_EQ(1, gmRemixTwelveCBStepPortraitStocks(&state, 0, 3, -1));

    CHECK_EQ(2, state.stocks_by_portrait[3]);
    CHECK_EQ(47, state.players[0].stocks_remaining);
    CHECK_EQ(48, state.players[1].stocks_remaining);
}

static void testStepStocksWrapsThroughDefeatedAtBothEnds(void)
{
    GMRemixTwelveCBState state;
    int32_t step;

    gmRemixTwelveCBInit(&state);
    state.stocks_by_portrait[5] = 0;
    gmRemixTwelveCBStepPortraitStocks(&state, 0, 5, -1);
    CHECK_EQ(-1, state.stocks_by_portrait[5]);
    CHECK_EQ(0, gmRemixTwelveCBGetPortraitStocks(&state, 5));

    gmRemixTwelveCBStepPortraitStocks(&state, 0, 5, -1);
    CHECK_EQ(3, state.stocks_by_portrait[5]);

    gmRemixTwelveCBStepPortraitStocks(&state, 0, 5, 1);
    CHECK_EQ(-1, state.stocks_by_portrait[5]);

    for (step = 0; step < 4; step++)
    {
        gmRemixTwelveCBStepPortraitStocks(&state, 0, 5, 1);
    }
    CHECK_EQ(3, state.stocks_by_portrait[5]);
    CHECK_EQ(51, state.players[0].stocks_remaining);
}

static void testStepStocksRejectsOutOfRangeArguments(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);

    CHECK_EQ(0, gmRemixTwelveCBStepPortraitStocks(&state, 2, 3, 1));
    CHECK_EQ(0, gmRemixTwelveCBStepPortraitStocks(&state, 0, 24, 1));
    CHECK_EQ(0, gmRemixTwelveCBStepPortraitStocks(&state, 0, -1, 1));
    CHECK_EQ(48, state.players[0].stocks_remaining);
}

static void testWasPortraitPlayedOnlyCountsGamesUpToTheCurrentOne(void)
{
    GMRemixTwelveCBState state;

    gmRemixTwelveCBInit(&state);
    CHECK_EQ(0, gmRemixTwelveCBWasPortraitPlayed(&state, 0, 0));

    gmRemixTwelveCBSetNextPortrait(&state, 0, 6);
    CHECK_EQ(0, gmRemixTwelveCBWasPortraitPlayed(&state, 0, 6));

    playGame(&state, 6, 2, 6, 2, 3, 3);
    CHECK_EQ(1, gmRemixTwelveCBWasPortraitPlayed(&state, 0, 6));
    CHECK_EQ(0, gmRemixTwelveCBWasPortraitPlayed(&state, 1, 6));
    CHECK_EQ(1, gmRemixTwelveCBWasPortraitPlayed(&state, 1, 2));
    CHECK_EQ(0, gmRemixTwelveCBWasPortraitPlayed(&state, 0, 7));
}

static void testClosedPortGoesBackAfterHoldingB(void)
{
    int32_t held_frames = 0;
    int i;

    for (i = 0; i < GMREMIX_TWELVECB_BACK_HOLD_FRAMES - 1; i++)
    {
        CHECK_EQ(0, gmRemixTwelveCBStepBackHold(&held_frames, 1));
    }
    CHECK_EQ(1, gmRemixTwelveCBStepBackHold(&held_frames, 1));
}

static void testClosedPortStartsOverWhenBIsReleased(void)
{
    int32_t held_frames = GMREMIX_TWELVECB_BACK_HOLD_FRAMES - 1;

    CHECK_EQ(0, gmRemixTwelveCBStepBackHold(&held_frames, 0));
    CHECK_EQ(0, held_frames);
    CHECK_EQ(0, gmRemixTwelveCBStepBackHold(&held_frames, 1));
}

void remixTestTwelveCBRules(void)
{
    printf("twelvecb rules\n");
    RUN_TEST(testInitGivesFourStocksToEveryCharacter);
    RUN_TEST(testUpdateStocksRestartsPoolsOnlyWhenChanged);
    RUN_TEST(testPortraitOutOfRangeCountsAsDefeated);
    RUN_TEST(testFirstGameStartsWithThePortraitStocks);
    RUN_TEST(testKoTakesOneStockFromThePoolAndThePortrait);
    RUN_TEST(testBattleCompletesWhenThePoolIsEmpty);
    RUN_TEST(testWinnerKeepsTheStocksOfThePreviousGame);
    RUN_TEST(testLastStockLeftFallsBackToThePortraitStocks);
    RUN_TEST(testDefeatedPortraitIsNotReusedWithZeroStocks);
    RUN_TEST(testPortraitFollowsTheCharacterSet);
    RUN_TEST(testBestCharacterTakesTheMostStocksAndBreaksTiesByFewerLost);
    RUN_TEST(testBestCharacterIsUnsetBeforeTheBattleStarts);
    RUN_TEST(testGameRecordsStopAtTheLimitInsteadOfOverrunning);
    RUN_TEST(testWinnerMustKeepThePortraitHeWonWith);
    RUN_TEST(testWinnerKeepsHisPortraitOnceTheBattleIsOver);
    RUN_TEST(testOnlyTheTwoPlayersMayPauseATwelveCharacterBattle);
    RUN_TEST(testUndoGameReturnsTheStocksLostThisGame);
    RUN_TEST(testCollectRandomPortraitsListsTheGamesStartedFromRandom);
    RUN_TEST(testCollectRandomPortraitsIsEmptyBeforeTheBattleStartsOrForABadPort);
    RUN_TEST(testUndoGameForgetsTheRandomFlagOfTheGame);
    RUN_TEST(testUndoGameCountsAPlayerThatLostEveryStock);
    RUN_TEST(testUndoGameKeepsTheEarlierGamesAndTheStatus);
    RUN_TEST(testUndoGameBeforeAnyGameChangesNothing);
    RUN_TEST(testResetPassesTheControlToAHumanOpponent);
    RUN_TEST(testResetNamesTheRequestingPlayer);
    RUN_TEST(testStepStocksMovesThePortraitAndThePool);
    RUN_TEST(testStepStocksWrapsThroughDefeatedAtBothEnds);
    RUN_TEST(testStepStocksRejectsOutOfRangeArguments);
    RUN_TEST(testWasPortraitPlayedOnlyCountsGamesUpToTheCurrentOne);
    RUN_TEST(testClosedPortGoesBackAfterHoldingB);
    RUN_TEST(testClosedPortStartsOverWhenBIsReleased);
}
