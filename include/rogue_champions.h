#ifndef GUARD_ROGUE_CHAMPIONS_H
#define GUARD_ROGUE_CHAMPIONS_H

#include "global.h"
#include "main.h"

// Number of mons brought into battle (chosen from a generated 6).
#define CHAMPIONS_PARTY_SIZE 4

// Set TRUE while a Champions-mode battle is being set up / fought, so that
// engine gates (mega evolution, battle gimmicks) know to always allow them.
extern bool8 gChampionsModeActive;

// Boot entry: replaces the normal title/intro path (see ld_script_modern.ld).
void CB2_InitChampionsMenu(void);

// Generates a full team of 6 distinct, fully-built level-50 mons into `out6`
// (Species Clause + Item Clause enforced). Defined in Milestone 2.
void Champions_GenerateTeam(struct Pokemon *out6);

// Launches the doubles AI battle using the gPlayerParty / gEnemyParty that the
// caller has already populated (Champions_GenerateTeam, then narrowed to 4 via
// the selection screen / CB2_ChampionsAfterSelect), and arranges to return to
// the menu afterwards. Defined in Milestone 1.
void Champions_StartBattle(void);

// Invoked (via CB2_ChampionsBattleEnd in battle_tower.c) once the battle ends;
// reads gBattleOutcome and shows the result screen. Defined in Milestone 1.
void Champions_OnBattleEnd(void);

// Shows the player's 6 (already in gPlayerParty) and lets them pick CHAMPIONS_PARTY_SIZE
// of them (pick order = battle order, first two lead). On confirm it reorders gPlayerParty
// in place to the chosen 4 (zeroing the rest), sets the party count, then runs `onConfirm`.
void Champions_DoSelectScreen(MainCallback onConfirm);

// Runs after the player confirms their pick of 4 (gPlayerParty now holds the chosen 4).
// Trims the AI's generated 6 down to its first 4, then starts the battle.
void CB2_ChampionsAfterSelect(void);

#endif // GUARD_ROGUE_CHAMPIONS_H
