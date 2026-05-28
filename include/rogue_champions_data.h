#ifndef GUARD_ROGUE_CHAMPIONS_DATA_H
#define GUARD_ROGUE_CHAMPIONS_DATA_H

#include "global.h"
#include "constants/species.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/abilities.h"
#include "constants/pokemon.h"

struct ChampionsMonSet
{
    u16 species;
    u16 heldItem;          // a Mega Stone here makes the mon a Mega
    u16 moves[MAX_MON_MOVES];
    u16 ability;           // u16: expansion ability IDs exceed 255
    u8  nature;
    u8  evs[NUM_STATS];    // HP, Atk, Def, SpAtk, SpDef, Speed
};

static const struct ChampionsMonSet gChampionsSets[] =
{
    {   // Mega
        .species = SPECIES_VENUSAUR, .heldItem = ITEM_VENUSAURITE,
        .moves = { MOVE_SLUDGE_BOMB, MOVE_GIGA_DRAIN, MOVE_SLEEP_POWDER, MOVE_PROTECT },
        .ability = ABILITY_CHLOROPHYLL, .nature = NATURE_MODEST,
        .evs = { 252, 0, 0, 252, 4, 0 },
    },
    {   // Mega
        .species = SPECIES_GARDEVOIR, .heldItem = ITEM_GARDEVOIRITE,
        .moves = { MOVE_HYPER_VOICE, MOVE_DAZZLING_GLEAM, MOVE_PSYSHOCK, MOVE_PROTECT },
        .ability = ABILITY_TRACE, .nature = NATURE_TIMID,
        .evs = { 4, 0, 0, 252, 0, 252 },
    },
    {
        .species = SPECIES_GARCHOMP, .heldItem = ITEM_LIFE_ORB,
        .moves = { MOVE_EARTHQUAKE, MOVE_DRAGON_CLAW, MOVE_ROCK_SLIDE, MOVE_PROTECT },
        .ability = ABILITY_ROUGH_SKIN, .nature = NATURE_JOLLY,
        .evs = { 0, 252, 0, 0, 4, 252 },
    },
    {
        .species = SPECIES_TYRANITAR, .heldItem = ITEM_CHOPLE_BERRY,
        .moves = { MOVE_ROCK_SLIDE, MOVE_CRUNCH, MOVE_ICE_PUNCH, MOVE_PROTECT },
        .ability = ABILITY_SAND_STREAM, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {
        .species = SPECIES_DRAGONITE, .heldItem = ITEM_LUM_BERRY,
        .moves = { MOVE_DRAGON_DANCE, MOVE_DUAL_WINGBEAT, MOVE_EARTHQUAKE, MOVE_PROTECT },
        .ability = ABILITY_MULTISCALE, .nature = NATURE_ADAMANT,
        .evs = { 172, 252, 0, 0, 4, 80 },
    },
    {
        .species = SPECIES_AZUMARILL, .heldItem = ITEM_CHOICE_BAND,
        .moves = { MOVE_PLAY_ROUGH, MOVE_AQUA_JET, MOVE_WATERFALL, MOVE_SUPERPOWER },
        .ability = ABILITY_HUGE_POWER, .nature = NATURE_ADAMANT,
        .evs = { 244, 252, 0, 0, 12, 0 },
    },
    {
        .species = SPECIES_INCINEROAR, .heldItem = ITEM_SITRUS_BERRY,
        .moves = { MOVE_FAKE_OUT, MOVE_FLARE_BLITZ, MOVE_KNOCK_OFF, MOVE_PARTING_SHOT },
        .ability = ABILITY_INTIMIDATE, .nature = NATURE_CAREFUL,
        .evs = { 252, 4, 0, 0, 252, 0 },
    },
    {
        .species = SPECIES_KINGAMBIT, .heldItem = ITEM_LEFTOVERS,
        .moves = { MOVE_SUCKER_PUNCH, MOVE_IRON_HEAD, MOVE_SWORDS_DANCE, MOVE_PROTECT },
        .ability = ABILITY_DEFIANT, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {
        .species = SPECIES_SNEASLER, .heldItem = ITEM_FOCUS_SASH,
        .moves = { MOVE_CLOSE_COMBAT, MOVE_DIRE_CLAW, MOVE_FAKE_OUT, MOVE_PROTECT },
        .ability = ABILITY_UNBURDEN, .nature = NATURE_JOLLY,
        .evs = { 0, 252, 0, 0, 4, 252 },
    },
    {   // Mega
        .species = SPECIES_SCIZOR, .heldItem = ITEM_SCIZORITE,
        .moves = { MOVE_BULLET_PUNCH, MOVE_BUG_BITE, MOVE_SWORDS_DANCE, MOVE_PROTECT },
        .ability = ABILITY_TECHNICIAN, .nature = NATURE_ADAMANT,
        .evs = { 248, 252, 0, 0, 8, 0 },
    },
    {
        .species = SPECIES_HYDREIGON, .heldItem = ITEM_CHOICE_SPECS,
        .moves = { MOVE_DRACO_METEOR, MOVE_DARK_PULSE, MOVE_FLAMETHROWER, MOVE_EARTH_POWER },
        .ability = ABILITY_LEVITATE, .nature = NATURE_TIMID,
        .evs = { 0, 0, 0, 252, 4, 252 },
    },
    {
        .species = SPECIES_ROTOM_HEAT, .heldItem = ITEM_SAFETY_GOGGLES,
        .moves = { MOVE_OVERHEAT, MOVE_THUNDERBOLT, MOVE_NASTY_PLOT, MOVE_PROTECT },
        .ability = ABILITY_LEVITATE, .nature = NATURE_MODEST,
        .evs = { 252, 0, 0, 252, 0, 4 },
    },
};

#define CHAMPIONS_SET_COUNT (ARRAY_COUNT(gChampionsSets))

#endif // GUARD_ROGUE_CHAMPIONS_DATA_H
