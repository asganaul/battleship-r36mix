/**
 * test_1p_coop_rules.c - unit tests of the Classic Co-op rules (sc/sc1pmode/sc1pcooprules.c) and of its character select
 * (mn/mnplayers/mnplayerscooprules.c).
 */

#include "test_check.h"

#include "mn/mnplayers/mnplayerscooprules.h"
#include "sc/sc1pmode/sc1pcooprules.h"

static void testCoopIgnoresTheStageTeamAttack(void)
{
    CHECK_EQ(0, sc1PCoopRulesTeamAttack(1, 0, 1));
    CHECK_EQ(0, sc1PCoopRulesTeamAttack(1, 0, 0));
    CHECK_EQ(1, sc1PCoopRulesTeamAttack(1, 1, 0));
    CHECK_EQ(1, sc1PCoopRulesTeamAttack(1, 1, 1));
}

static void testSoloRunKeepsTheStageTeamAttack(void)
{
    CHECK_EQ(1, sc1PCoopRulesTeamAttack(0, 0, 1));
    CHECK_EQ(0, sc1PCoopRulesTeamAttack(0, 1, 0));
}

static void testTwoPlayerScreenClosesSlots3And4(void)
{
    CHECK_EQ(0, mnPlayersCoopRulesIsSlotClosed(1, 0));
    CHECK_EQ(0, mnPlayersCoopRulesIsSlotClosed(1, 1));
    CHECK_EQ(1, mnPlayersCoopRulesIsSlotClosed(1, 2));
    CHECK_EQ(1, mnPlayersCoopRulesIsSlotClosed(1, 3));
}

static void testVersusScreenKeepsEverySlotOpen(void)
{
    int player;

    for (player = 0; player < 4; player++)
    {
        CHECK_EQ(0, mnPlayersCoopRulesIsSlotClosed(0, player));
    }
}

static void testArrowStepFollowsTheCursorTip(void)
{
    const float left_x = 190.0F + MNPLAYERSCOOP_OPTIONS_SHIFT_X - 20.0F;
    const float right_x = 258.0F + MNPLAYERSCOOP_OPTIONS_SHIFT_X - 20.0F;
    const float level_y = MNPLAYERSCOOP_LEVEL_HIT_Y - 3.0F;
    const float stock_y = MNPLAYERSCOOP_STOCK_HIT_Y - 3.0F;

    CHECK_EQ(-1, mnPlayersCoopRulesGetArrowStep(left_x, level_y, MNPLAYERSCOOP_LEVEL_HIT_Y));
    CHECK_EQ(1, mnPlayersCoopRulesGetArrowStep(right_x, level_y, MNPLAYERSCOOP_LEVEL_HIT_Y));
    CHECK_EQ(-1, mnPlayersCoopRulesGetArrowStep(left_x, stock_y, MNPLAYERSCOOP_STOCK_HIT_Y));
    CHECK_EQ(0, mnPlayersCoopRulesGetArrowStep(left_x, stock_y, MNPLAYERSCOOP_LEVEL_HIT_Y));
    CHECK_EQ(0, mnPlayersCoopRulesGetArrowStep(left_x - 1.0F, level_y, MNPLAYERSCOOP_LEVEL_HIT_Y));
    CHECK_EQ(0, mnPlayersCoopRulesGetArrowStep(right_x + 23.0F, level_y, MNPLAYERSCOOP_LEVEL_HIT_Y));
}

static void testOptionStopsAtBothEnds(void)
{
    CHECK_EQ(1, mnPlayersCoopRulesStepValue(0, 1, 4));
    CHECK_EQ(4, mnPlayersCoopRulesStepValue(4, 1, 4));
    CHECK_EQ(3, mnPlayersCoopRulesStepValue(4, -1, 4));
    CHECK_EQ(0, mnPlayersCoopRulesStepValue(0, -1, 4));
}

void remixTest1PCoopRules(void)
{
    printf("1p coop rules\n");
    RUN_TEST(testCoopIgnoresTheStageTeamAttack);
    RUN_TEST(testSoloRunKeepsTheStageTeamAttack);
    RUN_TEST(testTwoPlayerScreenClosesSlots3And4);
    RUN_TEST(testVersusScreenKeepsEverySlotOpen);
    RUN_TEST(testArrowStepFollowsTheCursorTip);
    RUN_TEST(testOptionStopsAtBothEnds);
}
