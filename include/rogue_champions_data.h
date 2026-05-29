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
    // --- MEGAS (held item is the Mega Stone; base species + base ability) ---
    {   // 1. Mega Venusaur
        .species = SPECIES_VENUSAUR, .heldItem = ITEM_VENUSAURITE,
        .moves = { MOVE_SLUDGE_BOMB, MOVE_GIGA_DRAIN, MOVE_EARTH_POWER, MOVE_PROTECT },
        .ability = ABILITY_OVERGROW, .nature = NATURE_MODEST,
        .evs = { 252, 0, 4, 252, 0, 0 },
    },
    {   // 2. Mega Charizard Y
        .species = SPECIES_CHARIZARD, .heldItem = ITEM_CHARIZARDITE_Y,
        .moves = { MOVE_HEAT_WAVE, MOVE_SOLAR_BEAM, MOVE_AIR_SLASH, MOVE_PROTECT },
        .ability = ABILITY_BLAZE, .nature = NATURE_TIMID,
        .evs = { 0, 0, 0, 252, 4, 252 },
    },
    {   // 3. Mega Gardevoir
        .species = SPECIES_GARDEVOIR, .heldItem = ITEM_GARDEVOIRITE,
        .moves = { MOVE_HYPER_VOICE, MOVE_PSYCHIC, MOVE_TRICK_ROOM, MOVE_PROTECT },
        .ability = ABILITY_TRACE, .nature = NATURE_MODEST,
        .evs = { 252, 0, 0, 252, 4, 0 },
    },
    {   // 4. Mega Tyranitar
        .species = SPECIES_TYRANITAR, .heldItem = ITEM_TYRANITARITE,
        .moves = { MOVE_ROCK_SLIDE, MOVE_KNOCK_OFF, MOVE_LOW_KICK, MOVE_PROTECT },
        .ability = ABILITY_SAND_STREAM, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {   // 5. Mega Scizor
        .species = SPECIES_SCIZOR, .heldItem = ITEM_SCIZORITE,
        .moves = { MOVE_BULLET_PUNCH, MOVE_BUG_BITE, MOVE_SWORDS_DANCE, MOVE_PROTECT },
        .ability = ABILITY_TECHNICIAN, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {   // 6. Mega Gengar
        .species = SPECIES_GENGAR, .heldItem = ITEM_GENGARITE,
        .moves = { MOVE_SHADOW_BALL, MOVE_SLUDGE_BOMB, MOVE_ICY_WIND, MOVE_PROTECT },
        .ability = ABILITY_LEVITATE, .nature = NATURE_TIMID,
        .evs = { 0, 0, 0, 252, 4, 252 },
    },
    {   // 7. Mega Kangaskhan
        .species = SPECIES_KANGASKHAN, .heldItem = ITEM_KANGASKHANITE,
        .moves = { MOVE_FAKE_OUT, MOVE_DOUBLE_EDGE, MOVE_SUCKER_PUNCH, MOVE_POWER_UP_PUNCH },
        .ability = ABILITY_SCRAPPY, .nature = NATURE_ADAMANT,
        .evs = { 4, 252, 0, 0, 0, 252 },
    },
    {   // 8. Mega Heracross
        .species = SPECIES_HERACROSS, .heldItem = ITEM_HERACRONITE,
        .moves = { MOVE_CLOSE_COMBAT, MOVE_PIN_MISSILE, MOVE_ROCK_BLAST, MOVE_PROTECT },
        .ability = ABILITY_GUTS, .nature = NATURE_ADAMANT,
        .evs = { 4, 252, 0, 0, 0, 252 },
    },
    {   // 9. Mega Aerodactyl
        .species = SPECIES_AERODACTYL, .heldItem = ITEM_AERODACTYLITE,
        .moves = { MOVE_ROCK_SLIDE, MOVE_DUAL_WINGBEAT, MOVE_TAILWIND, MOVE_PROTECT },
        .ability = ABILITY_ROCK_HEAD, .nature = NATURE_JOLLY,
        .evs = { 4, 252, 0, 0, 0, 252 },
    },
    {   // 10. Mega Gyarados
        .species = SPECIES_GYARADOS, .heldItem = ITEM_GYARADOSITE,
        .moves = { MOVE_WATERFALL, MOVE_CRUNCH, MOVE_DRAGON_DANCE, MOVE_PROTECT },
        .ability = ABILITY_INTIMIDATE, .nature = NATURE_ADAMANT,
        .evs = { 4, 252, 0, 0, 0, 252 },
    },

    // --- NON-MEGA META ---
    {   // 11. Sneasler
        .species = SPECIES_SNEASLER, .heldItem = ITEM_WHITE_HERB,
        .moves = { MOVE_CLOSE_COMBAT, MOVE_DIRE_CLAW, MOVE_FAKE_OUT, MOVE_PROTECT },
        .ability = ABILITY_UNBURDEN, .nature = NATURE_JOLLY,
        .evs = { 0, 252, 0, 0, 4, 252 },
    },
    {   // 12. Garchomp
        .species = SPECIES_GARCHOMP, .heldItem = ITEM_LIFE_ORB,
        .moves = { MOVE_EARTHQUAKE, MOVE_DRAGON_CLAW, MOVE_ROCK_SLIDE, MOVE_PROTECT },
        .ability = ABILITY_ROUGH_SKIN, .nature = NATURE_JOLLY,
        .evs = { 0, 252, 0, 0, 4, 252 },
    },
    {   // 13. Kingambit
        .species = SPECIES_KINGAMBIT, .heldItem = ITEM_BLACK_GLASSES,
        .moves = { MOVE_SUCKER_PUNCH, MOVE_KOWTOW_CLEAVE, MOVE_IRON_HEAD, MOVE_PROTECT },
        .ability = ABILITY_DEFIANT, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {   // 14. Basculegion
        .species = SPECIES_BASCULEGION, .heldItem = ITEM_CHOICE_BAND,
        .moves = { MOVE_WAVE_CRASH, MOVE_LAST_RESPECTS, MOVE_AQUA_JET, MOVE_FLIP_TURN },
        .ability = ABILITY_ADAPTABILITY, .nature = NATURE_ADAMANT,
        .evs = { 0, 252, 0, 0, 4, 252 },
    },
    {   // 15. Incineroar
        .species = SPECIES_INCINEROAR, .heldItem = ITEM_SITRUS_BERRY,
        .moves = { MOVE_FAKE_OUT, MOVE_FLARE_BLITZ, MOVE_KNOCK_OFF, MOVE_PARTING_SHOT },
        .ability = ABILITY_INTIMIDATE, .nature = NATURE_CAREFUL,
        .evs = { 252, 0, 0, 0, 252, 4 },
    },
    {   // 16. Sinistcha
        .species = SPECIES_SINISTCHA, .heldItem = ITEM_LEFTOVERS,
        .moves = { MOVE_MATCHA_GOTCHA, MOVE_RAGE_POWDER, MOVE_TRICK_ROOM, MOVE_STRENGTH_SAP },
        .ability = ABILITY_HOSPITALITY, .nature = NATURE_BOLD,
        .evs = { 252, 0, 252, 0, 4, 0 },
    },
    {   // 17. Pelipper
        .species = SPECIES_PELIPPER, .heldItem = ITEM_FOCUS_SASH,
        .moves = { MOVE_HURRICANE, MOVE_WEATHER_BALL, MOVE_TAILWIND, MOVE_PROTECT },
        .ability = ABILITY_DRIZZLE, .nature = NATURE_MODEST,
        .evs = { 0, 0, 0, 252, 4, 252 },
    },
    {   // 18. Archaludon
        .species = SPECIES_ARCHALUDON, .heldItem = ITEM_ASSAULT_VEST,
        .moves = { MOVE_ELECTRO_SHOT, MOVE_FLASH_CANNON, MOVE_DRACO_METEOR, MOVE_BODY_PRESS },
        .ability = ABILITY_STAMINA, .nature = NATURE_MODEST,
        .evs = { 252, 0, 0, 252, 4, 0 },
    },
    {   // 19. Rotom-Wash
        .species = SPECIES_ROTOM_WASH, .heldItem = ITEM_SITRUS_BERRY,
        .moves = { MOVE_HYDRO_PUMP, MOVE_THUNDERBOLT, MOVE_WILL_O_WISP, MOVE_PROTECT },
        .ability = ABILITY_LEVITATE, .nature = NATURE_MODEST,
        .evs = { 252, 0, 4, 252, 0, 0 },
    },
    {   // 20. Farigiraf
        .species = SPECIES_FARIGIRAF, .heldItem = ITEM_MENTAL_HERB,
        .moves = { MOVE_TRICK_ROOM, MOVE_PSYCHIC, MOVE_HYPER_VOICE, MOVE_HELPING_HAND },
        .ability = ABILITY_ARMOR_TAIL, .nature = NATURE_QUIET,
        .evs = { 252, 0, 4, 252, 0, 0 },
    },
    {   // 21. Milotic
        .species = SPECIES_MILOTIC, .heldItem = ITEM_LEFTOVERS,
        .moves = { MOVE_SCALD, MOVE_RECOVER, MOVE_ICY_WIND, MOVE_PROTECT },
        .ability = ABILITY_COMPETITIVE, .nature = NATURE_BOLD,
        .evs = { 252, 0, 252, 4, 0, 0 },
    },
    {   // 22. Whimsicott
        .species = SPECIES_WHIMSICOTT, .heldItem = ITEM_COVERT_CLOAK,
        .moves = { MOVE_MOONBLAST, MOVE_TAILWIND, MOVE_ENCORE, MOVE_PROTECT },
        .ability = ABILITY_PRANKSTER, .nature = NATURE_TIMID,
        .evs = { 4, 0, 0, 252, 0, 252 },
    },
    {   // 23. Sylveon
        .species = SPECIES_SYLVEON, .heldItem = ITEM_PIXIE_PLATE,
        .moves = { MOVE_HYPER_VOICE, MOVE_MYSTICAL_FIRE, MOVE_QUICK_ATTACK, MOVE_PROTECT },
        .ability = ABILITY_PIXILATE, .nature = NATURE_MODEST,
        .evs = { 252, 0, 4, 252, 0, 0 },
    },
    {   // 24. Talonflame
        .species = SPECIES_TALONFLAME, .heldItem = ITEM_SHARP_BEAK,
        .moves = { MOVE_BRAVE_BIRD, MOVE_FLARE_BLITZ, MOVE_TAILWIND, MOVE_PROTECT },
        .ability = ABILITY_GALE_WINGS, .nature = NATURE_JOLLY,
        .evs = { 4, 252, 0, 0, 0, 252 },
    },
    {   // 25. Maushold
        .species = SPECIES_MAUSHOLD, .heldItem = ITEM_WIDE_LENS,
        .moves = { MOVE_FOLLOW_ME, MOVE_SUPER_FANG, MOVE_TAUNT, MOVE_PROTECT },
        .ability = ABILITY_FRIEND_GUARD, .nature = NATURE_JOLLY,
        .evs = { 252, 0, 4, 0, 0, 252 },
    },
    {   // 26. Corviknight
        .species = SPECIES_CORVIKNIGHT, .heldItem = ITEM_ROCKY_HELMET,
        .moves = { MOVE_BRAVE_BIRD, MOVE_BODY_PRESS, MOVE_ROOST, MOVE_TAILWIND },
        .ability = ABILITY_MIRROR_ARMOR, .nature = NATURE_IMPISH,
        .evs = { 252, 0, 252, 0, 4, 0 },
    },
    {   // 27. Dragonite
        .species = SPECIES_DRAGONITE, .heldItem = ITEM_LUM_BERRY,
        .moves = { MOVE_DRAGON_DANCE, MOVE_DUAL_WINGBEAT, MOVE_EARTHQUAKE, MOVE_EXTREME_SPEED },
        .ability = ABILITY_MULTISCALE, .nature = NATURE_ADAMANT,
        .evs = { 172, 252, 0, 0, 4, 80 },
    },
    {   // 28. Aegislash
        .species = SPECIES_AEGISLASH, .heldItem = ITEM_WEAKNESS_POLICY,
        .moves = { MOVE_SHADOW_BALL, MOVE_FLASH_CANNON, MOVE_WIDE_GUARD, MOVE_KINGS_SHIELD },
        .ability = ABILITY_STANCE_CHANGE, .nature = NATURE_QUIET,
        .evs = { 252, 0, 0, 252, 4, 0 },
    },
    {   // 29. Dragapult
        .species = SPECIES_DRAGAPULT, .heldItem = ITEM_CHOICE_SPECS,
        .moves = { MOVE_DRACO_METEOR, MOVE_SHADOW_BALL, MOVE_FLAMETHROWER, MOVE_U_TURN },
        .ability = ABILITY_CLEAR_BODY, .nature = NATURE_TIMID,
        .evs = { 0, 0, 0, 252, 4, 252 },
    },
    {   // 30. Hydreigon
        .species = SPECIES_HYDREIGON, .heldItem = ITEM_LIFE_ORB,
        .moves = { MOVE_DRACO_METEOR, MOVE_DARK_PULSE, MOVE_HEAT_WAVE, MOVE_FLASH_CANNON },
        .ability = ABILITY_LEVITATE, .nature = NATURE_MODEST,
        .evs = { 0, 0, 0, 252, 4, 252 },
    },
    {   // 31. Volcarona
        .species = SPECIES_VOLCARONA, .heldItem = ITEM_LEFTOVERS,
        .moves = { MOVE_HEAT_WAVE, MOVE_BUG_BUZZ, MOVE_QUIVER_DANCE, MOVE_PROTECT },
        .ability = ABILITY_FLAME_BODY, .nature = NATURE_MODEST,
        .evs = { 252, 0, 4, 252, 0, 0 },
    },
    {   // 32. Arcanine
        .species = SPECIES_ARCANINE, .heldItem = ITEM_SAFETY_GOGGLES,
        .moves = { MOVE_FLARE_BLITZ, MOVE_EXTREME_SPEED, MOVE_SNARL, MOVE_PROTECT },
        .ability = ABILITY_INTIMIDATE, .nature = NATURE_ADAMANT,
        .evs = { 252, 252, 0, 0, 4, 0 },
    },
    {   // 33. Garganacl
        .species = SPECIES_GARGANACL, .heldItem = ITEM_LEFTOVERS,
        .moves = { MOVE_SALT_CURE, MOVE_RECOVER, MOVE_WIDE_GUARD, MOVE_PROTECT },
        .ability = ABILITY_PURIFYING_SALT, .nature = NATURE_CAREFUL,
        .evs = { 252, 0, 4, 0, 252, 0 },
    },
    {   // 34. Glimmora
        .species = SPECIES_GLIMMORA, .heldItem = ITEM_POWER_HERB,
        .moves = { MOVE_METEOR_BEAM, MOVE_SLUDGE_BOMB, MOVE_EARTH_POWER, MOVE_SPIKY_SHIELD },
        .ability = ABILITY_TOXIC_DEBRIS, .nature = NATURE_MODEST,
        .evs = { 0, 0, 0, 252, 4, 252 },
    },
    {   // 35. Mimikyu
        .species = SPECIES_MIMIKYU, .heldItem = ITEM_MAGO_BERRY,
        .moves = { MOVE_PLAY_ROUGH, MOVE_SHADOW_SNEAK, MOVE_SWORDS_DANCE, MOVE_TRICK_ROOM },
        .ability = ABILITY_DISGUISE, .nature = NATURE_JOLLY,
        .evs = { 4, 252, 0, 0, 0, 252 },
    },
    {   // 36. Hatterene
        .species = SPECIES_HATTERENE, .heldItem = ITEM_SITRUS_BERRY,
        .moves = { MOVE_DAZZLING_GLEAM, MOVE_PSYCHIC, MOVE_MYSTICAL_FIRE, MOVE_TRICK_ROOM },
        .ability = ABILITY_MAGIC_BOUNCE, .nature = NATURE_QUIET,
        .evs = { 252, 0, 4, 252, 0, 0 },
    },
    {   // 37. Mega Lucario
        .species = SPECIES_LUCARIO, .heldItem = ITEM_LUCARIONITE,
        .moves = { MOVE_METEOR_MASH, MOVE_CLOSE_COMBAT, MOVE_BULLET_PUNCH, MOVE_PROTECT },
        .ability = ABILITY_INNER_FOCUS, .nature = NATURE_ADAMANT,
        .evs = { 0, 252, 0, 0, 4, 252 },
    },
    {   // 38. Tauros-Paldea-Aqua
        .species = SPECIES_TAUROS_PALDEAN_AQUA_BREED, .heldItem = ITEM_MYSTIC_WATER,
        .moves = { MOVE_WAVE_CRASH, MOVE_CLOSE_COMBAT, MOVE_AQUA_JET, MOVE_PROTECT },
        .ability = ABILITY_INTIMIDATE, .nature = NATURE_JOLLY,
        .evs = { 0, 252, 0, 0, 4, 252 },
    },
    {   // 39. Salazzle
        .species = SPECIES_SALAZZLE, .heldItem = ITEM_BLACK_SLUDGE,
        .moves = { MOVE_HEAT_WAVE, MOVE_SLUDGE_BOMB, MOVE_FAKE_OUT, MOVE_PROTECT },
        .ability = ABILITY_CORROSION, .nature = NATURE_TIMID,
        .evs = { 0, 0, 0, 252, 4, 252 },
    },
    {   // 40. Clefable
        .species = SPECIES_CLEFABLE, .heldItem = ITEM_LEFTOVERS,
        .moves = { MOVE_MOONBLAST, MOVE_FOLLOW_ME, MOVE_HELPING_HAND, MOVE_PROTECT },
        .ability = ABILITY_MAGIC_GUARD, .nature = NATURE_CALM,
        .evs = { 252, 0, 4, 0, 252, 0 },
    },
};

#define CHAMPIONS_SET_COUNT (ARRAY_COUNT(gChampionsSets))

#endif // GUARD_ROGUE_CHAMPIONS_DATA_H
