#include "global.h"
#include "test/battle.h"

DOUBLE_BATTLE_TEST("Champions: a doubles battle with a Mega resolves")
{
    GIVEN {
        PLAYER(SPECIES_VENUSAUR) { Item(ITEM_VENUSAURITE); Level(50); }
        PLAYER(SPECIES_GARCHOMP) { Level(50); }
        OPPONENT(SPECIES_GARDEVOIR) { Item(ITEM_GARDEVOIRITE); Level(50); }
        OPPONENT(SPECIES_TYRANITAR) { Level(50); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, megaEvolve: TRUE); }
    } SCENE {
        MESSAGE("Venusaur has Mega Evolved into Mega Venusaur!");
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_VENUSAUR_MEGA);
    }
}
