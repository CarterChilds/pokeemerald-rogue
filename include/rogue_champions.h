#ifndef GUARD_ROGUE_CHAMPIONS_H
#define GUARD_ROGUE_CHAMPIONS_H

#include "global.h"

// Set TRUE while a Champions-mode battle is being set up / fought, so that
// engine gates (mega evolution, battle gimmicks) know to always allow them.
extern bool8 gChampionsModeActive;

// Boot entry: replaces the normal title/intro path (see ld_script_modern.ld).
void CB2_InitChampionsMenu(void);

// Generates a full team of 6 distinct, fully-built level-50 mons into `out6`
// (Species Clause + Item Clause enforced). Defined in Milestone 2.
void Champions_GenerateTeam(struct Pokemon *out6);

// Launches the doubles AI battle using the gPlayerParty / gEnemyParty that the
// caller has already populated (e.g. Champions_PrepareAutoTeams), and arranges to
// return to the menu afterwards. Defined in Milestone 1.
void Champions_StartBattle(void);

// Invoked (via CB2_ChampionsBattleEnd in battle_tower.c) once the battle ends;
// reads gBattleOutcome and shows the result screen. Defined in Milestone 1.
void Champions_OnBattleEnd(void);

#endif // GUARD_ROGUE_CHAMPIONS_H
