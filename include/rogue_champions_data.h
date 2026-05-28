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
    {
        .species = SPECIES_VENUSAUR, .heldItem = ITEM_VENUSAURITE,
        .moves = { MOVE_SLUDGE_BOMB, MOVE_GIGA_DRAIN, MOVE_SLEEP_POWDER, MOVE_PROTECT },
        .ability = ABILITY_OVERGROW, .nature = NATURE_MODEST,
        .evs = { 252, 0, 4, 252, 0, 0 },
    },
    {
        .species = SPECIES_GARDEVOIR, .heldItem = ITEM_GARDEVOIRITE,
        .moves = { MOVE_PSYCHIC, MOVE_DAZZLING_GLEAM, MOVE_TRICK_ROOM, MOVE_PROTECT },
        .ability = ABILITY_TRACE, .nature = NATURE_MODEST,
        .evs = { 252, 0, 0, 252, 4, 0 },
    },
    {
        .species = SPECIES_GARCHOMP, .heldItem = ITEM_LIFE_ORB,
        .moves = { MOVE_EARTHQUAKE, MOVE_DRAGON_CLAW, MOVE_ROCK_SLIDE, MOVE_PROTECT },
        .ability = ABILITY_ROUGH_SKIN, .nature = NATURE_JOLLY,
        .evs = { 0, 252, 0, 0, 4, 252 },
    },
    {
        .species = SPECIES_ROTOM_HEAT, .heldItem = ITEM_SITRUS_BERRY,
        .moves = { MOVE_OVERHEAT, MOVE_THUNDERBOLT, MOVE_NASTY_PLOT, MOVE_PROTECT },
        .ability = ABILITY_LEVITATE, .nature = NATURE_TIMID,
        .evs = { 252, 0, 0, 252, 0, 4 },
    },
    {
        .species = SPECIES_AMOONGUSS, .heldItem = ITEM_LEFTOVERS,
        .moves = { MOVE_SPORE, MOVE_RAGE_POWDER, MOVE_POLLEN_PUFF, MOVE_PROTECT },
        .ability = ABILITY_REGENERATOR, .nature = NATURE_CALM,
        .evs = { 252, 0, 4, 0, 252, 0 },
    },
    {
        .species = SPECIES_LANDORUS_THERIAN, .heldItem = ITEM_ASSAULT_VEST,
        .moves = { MOVE_EARTHQUAKE, MOVE_ROCK_SLIDE, MOVE_U_TURN, MOVE_SUPERPOWER },
        .ability = ABILITY_INTIMIDATE, .nature = NATURE_ADAMANT,
        .evs = { 4, 252, 0, 0, 0, 252 },
    },
    {
        .species = SPECIES_HEATRAN, .heldItem = ITEM_SHUCA_BERRY,
        .moves = { MOVE_HEAT_WAVE, MOVE_EARTH_POWER, MOVE_FLASH_CANNON, MOVE_PROTECT },
        .ability = ABILITY_FLASH_FIRE, .nature = NATURE_MODEST,
        .evs = { 252, 0, 0, 252, 4, 0 },
    },
    {
        .species = SPECIES_TYRANITAR, .heldItem = ITEM_CHOPLE_BERRY,
        .moves = { MOVE_ROCK_SLIDE, MOVE_CRUNCH, MOVE_EARTHQUAKE, MOVE_PROTECT },
        .ability = ABILITY_SAND_STREAM, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {
        .species = SPECIES_METAGROSS, .heldItem = ITEM_OCCA_BERRY,
        .moves = { MOVE_METEOR_MASH, MOVE_BULLET_PUNCH, MOVE_ICE_PUNCH, MOVE_PROTECT },
        .ability = ABILITY_CLEAR_BODY, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {
        .species = SPECIES_TOGEKISS, .heldItem = ITEM_WISE_GLASSES,
        .moves = { MOVE_AIR_SLASH, MOVE_DAZZLING_GLEAM, MOVE_FOLLOW_ME, MOVE_PROTECT },
        .ability = ABILITY_SERENE_GRACE, .nature = NATURE_TIMID,
        .evs = { 252, 0, 0, 252, 4, 0 },
    },
    {
        .species = SPECIES_AZUMARILL, .heldItem = ITEM_CHOICE_BAND,
        .moves = { MOVE_PLAY_ROUGH, MOVE_AQUA_JET, MOVE_WATERFALL, MOVE_SUPERPOWER },
        .ability = ABILITY_HUGE_POWER, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {
        .species = SPECIES_DRAGONITE, .heldItem = ITEM_LUM_BERRY,
        .moves = { MOVE_DRAGON_DANCE, MOVE_DUAL_WINGBEAT, MOVE_EARTHQUAKE, MOVE_PROTECT },
        .ability = ABILITY_MULTISCALE, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
};

#define CHAMPIONS_SET_COUNT (ARRAY_COUNT(gChampionsSets))

#endif // GUARD_ROGUE_CHAMPIONS_DATA_H
