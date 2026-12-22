/**
 * test_1p_coop_rules.c - unit tests of the Classic Co-op rules (sc/sc1pmode/sc1pcooprules.c).
 */

#include "test_check.h"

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

void remixTest1PCoopRules(void)
{
    printf("1p coop rules\n");
    RUN_TEST(testCoopIgnoresTheStageTeamAttack);
    RUN_TEST(testSoloRunKeepsTheStageTeamAttack);
}
