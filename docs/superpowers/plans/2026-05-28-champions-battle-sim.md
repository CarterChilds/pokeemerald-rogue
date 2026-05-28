# Champions Battle Sim Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn this fork into a standalone Pokémon-Champions-style VGC doubles battle simulator: boot into a menu, hit "Battle", get a random team of 6 meta mons, pick 4, and fight one AI opponent in a doubles battle, then return to the menu.

**Architecture:** One new module (`src/rogue_champions.c` / `include/rogue_champions.h`) owns the boot menu, team generation, battle launch, and result screen. A hand-authored data table (`include/rogue_champions_data.h`) holds the Champions meta sets. Everything else reuses existing engine code: `CreateMon` + `Rogue_ApplyMonCompetitiveSet` for building mons, a new `SPECIAL_BATTLE_CHAMPIONS` battle type (modeled on the existing `SPECIAL_BATTLE_AUTOMATION`) for launching a trainer-less AI doubles battle, and an adapted copy of the Battle Factory selection screen for picking 4. The roguelike run/hub/path machinery is never entered.

**Tech Stack:** C (pokeemerald decomp + pokeemerald-expansion), GBA, devkitARM modern toolchain. Build: `make modern -j$(sysctl -n hw.ncpu)`. Tests: `make check`.

**Build reality:** The default build is debug (`RELEASE=0` ⇒ `ROGUE_DEBUG=1`). This plan does not depend on `ROGUE_DEBUG`; the new `SPECIAL_BATTLE_CHAMPIONS` path is guarded by its own (non-debug) condition so it works in both debug and release.

---

## Reuse map (what we lean on)

| Need | Existing code to reuse | Where |
|------|------------------------|-------|
| Boot callback symbol | `gInitialMainCB2` (linker-defined) | `ld_script_modern.ld:5` |
| Save/heap/options init | body of `CB2_InitCopyrightScreenAfterBootup` | `src/intro.c:1142` |
| Self-contained menu pattern | `CB2_InitOptionMenu` + task loop | `src/option_menu.c:446` |
| Build a level-50 mon then stamp a set | `CreateMon` + `Rogue_ApplyMonCompetitiveSet` | `src/rogue_controller.c:7721` |
| Launch trainer-less AI battle from built party | `SPECIAL_BATTLE_AUTOMATION` case | `src/battle_tower.c:2160`, `src/battle_main.c:2045` |
| Read outcome on return | `gBattleOutcome` | `include/constants/battle.h:94`, `src/battle_main.c:5750` |
| Pick-N-from-6 UI | Battle Factory select screen | `src/battle_factory_screen.c:1108` |
| Mega gate | `IsMegaEvolutionEnabled` / `AllowBattleGimics` | `src/rogue_controller.c:2780`, `:6634` |

**Key gotchas discovered (must respect):**
- `Rogue_ApplyMonCompetitiveSet` does **not** apply EVs and does **not** bulk-set IVs. We set EVs/IVs ourselves via `SetMonData`, then call `CalculateMonStats`.
- The `RoguePokemonCompetitiveSet` struct has **no `isMega`/EV/IV fields** — Mega is expressed purely by `heldItem` being a Mega Stone (`IS_MEGA_STONE`).
- `CB2_InitBattleInternal` regenerates `gEnemyParty` unless the special-battle skip-guard is hit — we must add a `SPECIAL_BATTLE_CHAMPIONS` branch to that guard.
- Mega is gated behind owning `ITEM_MEGA_RING` and a per-fight `AllowBattleGimics` roll — we add a Champions-mode override flag so megas are always allowed in our battles.

## File structure

- **Create** `include/rogue_champions.h` — public API (menu entry, team-gen, battle launch, mode flag).
- **Create** `src/rogue_champions.c` — menu, team generation, battle launch, result screen.
- **Create** `include/rogue_champions_data.h` — the meta data table (`struct ChampionsMonSet[]`).
- **Create** `src/rogue_champions_select.c` — adapted copy of the factory select screen (pick 4 of 6). (Kept separate so the large UI code is isolated and the original factory screen is untouched.)
- **Create** `test/battle/rogue_champions_doubles.c` — doubles + mega sanity test.
- **Modify** `ld_script_modern.ld:5` — repoint `gInitialMainCB2` to `CB2_InitChampionsMenu`.
- **Modify** `include/constants/battle_frontier.h` — add `SPECIAL_BATTLE_CHAMPIONS`.
- **Modify** `src/battle_tower.c` — handle `SPECIAL_BATTLE_CHAMPIONS` in `DoSpecialTrainerBattle`.
- **Modify** `src/battle_main.c:2045` — skip enemy-party regen for `SPECIAL_BATTLE_CHAMPIONS`.
- **Modify** `src/rogue_controller.c` — `IsMegaEvolutionEnabled` / `AllowBattleGimics` Champions-mode override.

---

## Milestone 0 — Boot into a stub Champions menu

**Outcome:** Building and running the ROM boots straight into a navigable "CHAMPIONS" menu with a "Battle" row. "Battle" does nothing yet. Proves boot repoint + init + menu rendering.

### Task 0.1: Create the module header and mode flag

**Files:**
- Create: `include/rogue_champions.h`

- [ ] **Step 1: Write the header**

```c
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

// Launches the doubles AI battle using gPlayerParty / gEnemyParty as already
// populated, and arranges to return to the menu. Defined in Milestone 1.
void Champions_StartBattle(void);

#endif // GUARD_ROGUE_CHAMPIONS_H
```

- [ ] **Step 2: Commit**

```bash
git add include/rogue_champions.h
git commit -m "Add rogue_champions header skeleton"
```

### Task 0.2: Create the menu module with boot init + rendering

**Files:**
- Create: `src/rogue_champions.c`

This models `src/option_menu.c` (a self-contained CB2 screen). The state-0 init replicates the save/heap/options setup normally done by `CB2_InitCopyrightScreenAfterBootup` (`src/intro.c:1142`), because we boot directly here and skip that screen.

- [ ] **Step 1: Write the menu module**

```c
#include "global.h"
#include "main.h"
#include "bg.h"
#include "gpu_regs.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "menu.h"
#include "window.h"
#include "string_util.h"
#include "save.h"
#include "new_game.h"
#include "sound.h"
#include "constants/rgb.h"
#include "rogue_save.h"
#include "rogue_champions.h"

bool8 gChampionsModeActive = FALSE;

enum {
    CHAMPIONS_MENU_BATTLE = 0,
    CHAMPIONS_MENU_COUNT
};

#define WIN_TITLE 0
#define WIN_MENU  1

static const struct BgTemplate sChampionsBgTemplates[] =
{
    { .bg = 1, .charBaseIndex = 1, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 0, .charBaseIndex = 1, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0 },
};

static const struct WindowTemplate sChampionsWinTemplates[] =
{
    { .bg = 1, .tilemapLeft = 2, .tilemapTop = 1, .width = 26, .height = 2,  .paletteNum = 1, .baseBlock = 2    },
    { .bg = 0, .tilemapLeft = 2, .tilemapTop = 5, .width = 26, .height = 14, .paletteNum = 1, .baseBlock = 0x36 },
    DUMMY_WIN_TEMPLATE
};

static const u8 sText_Title[] = _("CHAMPIONS");
static const u8 sText_Battle[] = _("BATTLE");

static const u8 *const sMenuRowText[CHAMPIONS_MENU_COUNT] =
{
    [CHAMPIONS_MENU_BATTLE] = sText_Battle,
};

#define TD_SELECTION 0

static void ChampionsMenu_RunInit(void); // replicates copyright-screen init
static void MainCB2(void);
static void VBlankCB(void);
static void Task_MenuFadeIn(u8 taskId);
static void Task_MenuInput(u8 taskId);
static void DrawMenuRows(void);
static void HighlightRow(u8 index);

static void ChampionsMenu_RunInit(void)
{
    SetSaveBlocksPointers(GetSaveBlocksPointersBaseOffset());
    RogueSave_UpdatePointers();
    ResetMenuAndMonGlobals();
    Save_ResetSaveCounters();
    // We don't care about persistence for a battle sim; always set defaults so
    // options (text speed, sound, battle scene) are sane and text renders.
    Sav2_ClearSetDefault();
    SetPokemonCryStereo(gSaveBlock2Ptr->optionsSound);
    InitHeap(gHeap, HEAP_SIZE);
}

void CB2_InitChampionsMenu(void)
{
    switch (gMain.state)
    {
    case 0:
        ChampionsMenu_RunInit();
        SetVBlankCallback(NULL);
        gMain.state++;
        break;
    case 1:
        DmaClearLarge16(3, (void *)(VRAM), VRAM_SIZE, 0x1000);
        DmaClear32(3, OAM, OAM_SIZE);
        DmaClear16(3, PLTT, PLTT_SIZE);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sChampionsBgTemplates, ARRAY_COUNT(sChampionsBgTemplates));
        InitWindows(sChampionsWinTemplates);
        DeactivateAllTextPrinters();
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_DARKEN);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        ShowBg(0);
        ShowBg(1);
        gMain.state++;
        break;
    case 2:
        ResetPaletteFade();
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        gMain.state++;
        break;
    case 3:
        LoadBgTiles(1, GetWindowFrameTilesPal(0)->tiles, 0x120, 0x1A2);
        LoadPalette(GetWindowFrameTilesPal(0)->pal, BG_PLTT_ID(7), PLTT_SIZE_4BPP);
        LoadPalette(GetTextWindowPalette(1), BG_PLTT_ID(1), PLTT_SIZE_4BPP);
        gMain.state++;
        break;
    case 4:
        PutWindowTilemap(WIN_TITLE);
        PutWindowTilemap(WIN_MENU);
        FillWindowPixelBuffer(WIN_TITLE, PIXEL_FILL(1));
        AddTextPrinterParameterized(WIN_TITLE, FONT_NORMAL, sText_Title, 8, 1, TEXT_SKIP_DRAW, NULL);
        CopyWindowToVram(WIN_TITLE, COPYWIN_FULL);
        DrawMenuRows();
        HighlightRow(0);
        gMain.state++;
        break;
    case 5:
    {
        u8 taskId = CreateTask(Task_MenuFadeIn, 0);
        gTasks[taskId].data[TD_SELECTION] = 0;
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_BLACK);
        SetVBlankCallback(VBlankCB);
        SetMainCallback2(MainCB2);
        break;
    }
    }
}

static void MainCB2(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCB(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void DrawMenuRows(void)
{
    u8 i;
    FillWindowPixelBuffer(WIN_MENU, PIXEL_FILL(1));
    for (i = 0; i < CHAMPIONS_MENU_COUNT; i++)
        AddTextPrinterParameterized(WIN_MENU, FONT_NORMAL, sMenuRowText[i], 8, i * 16 + 1, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(WIN_MENU, COPYWIN_FULL);
}

static void HighlightRow(u8 index)
{
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(16, DISPLAY_WIDTH - 16));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(index * 16 + 40, index * 16 + 56));
}

static void Task_MenuFadeIn(u8 taskId)
{
    if (!gPaletteFade.active)
        gTasks[taskId].func = Task_MenuInput;
}

static void Task_MenuInput(u8 taskId)
{
    u8 selection = gTasks[taskId].data[TD_SELECTION];

    if (JOY_NEW(DPAD_UP) && selection > 0)
    {
        selection--;
        gTasks[taskId].data[TD_SELECTION] = selection;
        HighlightRow(selection);
    }
    else if (JOY_NEW(DPAD_DOWN) && selection < CHAMPIONS_MENU_COUNT - 1)
    {
        selection++;
        gTasks[taskId].data[TD_SELECTION] = selection;
        HighlightRow(selection);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        switch (selection)
        {
        case CHAMPIONS_MENU_BATTLE:
            // Milestone 1 wires this to the battle flow.
            break;
        }
    }
}
```

- [ ] **Step 2: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles and links; `pokeemerald.gba` is produced. (Trailing `numfmt`/`stat -c` errors are cosmetic per CLAUDE.md.)

- [ ] **Step 3: Commit**

```bash
git add src/rogue_champions.c
git commit -m "Add Champions menu screen (renders, not yet wired to boot)"
```

### Task 0.3: Repoint the boot callback

**Files:**
- Modify: `ld_script_modern.ld:5`

- [ ] **Step 1: Change the symbol**

Find the line:
```
gInitialMainCB2 = CB2_InitCopyrightScreenAfterBootup;
```
Replace with:
```
gInitialMainCB2 = CB2_InitChampionsMenu;
```
Leave `ld_script_test.ld` untouched (it points at `CB2_TestRunner`, so `make check` is unaffected).

- [ ] **Step 2: Clean build (linker script changed)**

Run: `rm -rf build && make modern -j$(sysctl -n hw.ncpu)`
Expected: links successfully.

- [ ] **Step 3: Manual verification**

Run the ROM in mGBA. Expected: boots straight into the "CHAMPIONS" screen showing a "BATTLE" row; the highlight bar moves with up/down (only one row, so it stays put); text is crisp (proves options/heap init worked). No crash, no garbled text.

- [ ] **Step 4: Commit**

```bash
git add ld_script_modern.ld
git commit -m "Boot directly into the Champions menu"
```

---

## Milestone 1 — Hardcoded doubles battle + result loop

**Outcome:** "Battle" launches a doubles AI battle between two hardcoded level-50 teams (with at least one Mega), and on win/loss returns to a result screen, then back to the menu. Proves the full loop end-to-end before adding data/UI.

### Task 1.1: Add the `SPECIAL_BATTLE_CHAMPIONS` constant

**Files:**
- Modify: `include/constants/battle_frontier.h`

- [ ] **Step 1: Find the existing `SPECIAL_BATTLE_*` block**

Locate the run of `#define SPECIAL_BATTLE_*` constants (e.g. `SPECIAL_BATTLE_AUTOMATION` near line 48). Add a new one with the next free value (confirm the max in that block; the example below assumes the current max is 19 — use the actual next integer):

```c
#define SPECIAL_BATTLE_CHAMPIONS    20
```

- [ ] **Step 2: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles.

- [ ] **Step 3: Commit**

```bash
git add include/constants/battle_frontier.h
git commit -m "Add SPECIAL_BATTLE_CHAMPIONS constant"
```

### Task 1.2: Skip enemy-party regeneration for Champions battles

**Files:**
- Modify: `src/battle_main.c` (the special-battle skip-guard around line 2045)

- [ ] **Step 1: Find the existing automation skip-guard**

It currently reads (inside `CB2_InitBattleInternal`):
```c
#ifdef ROGUE_DEBUG
            if(gBattleScripting.specialTrainerBattleType == SPECIAL_BATTLE_AUTOMATION)
            {
                Rogue_Battle_StartTrainerBattle();
                Rogue_Battle_TrainerTeamReady();
                return CalculateEnemyPartyCount();
            }
#endif
```

- [ ] **Step 2: Add a non-debug Champions branch immediately before it**

```c
            if(gBattleScripting.specialTrainerBattleType == SPECIAL_BATTLE_CHAMPIONS)
            {
                Rogue_Battle_StartTrainerBattle();
                Rogue_Battle_TrainerTeamReady();
                return CalculateEnemyPartyCount();
            }
#ifdef ROGUE_DEBUG
            if(gBattleScripting.specialTrainerBattleType == SPECIAL_BATTLE_AUTOMATION)
            {
                Rogue_Battle_StartTrainerBattle();
                Rogue_Battle_TrainerTeamReady();
                return CalculateEnemyPartyCount();
            }
#endif
```

- [ ] **Step 3: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles.

- [ ] **Step 4: Commit**

```bash
git add src/battle_main.c
git commit -m "Preserve hand-built enemy party for Champions battles"
```

### Task 1.3: Launch + result-return wiring in `DoSpecialTrainerBattle`

**Files:**
- Modify: `src/battle_tower.c` (the `DoSpecialTrainerBattle` switch near line 2160, and add a return callback)

- [ ] **Step 1: Add the Champions case to the switch**

Model it on the `SPECIAL_BATTLE_AUTOMATION` case but force doubles and route the return callback to our own handler. Add inside the `switch (gSpecialVar_0x8004)` in `DoSpecialTrainerBattle`:

```c
    case SPECIAL_BATTLE_CHAMPIONS:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE;
        gBattleScripting.specialTrainerBattleType = SPECIAL_BATTLE_CHAMPIONS;
        BattleSetup_ConfigureAutomationTrainerBattle();
        gMain.savedCallback = CB2_ChampionsBattleEnd;
        SetMainCallback2(CB2_InitBattle);
        break;
```

Note: we skip the on-field battle transition (`BattleTransition_StartOnField`) because there is no overworld loaded; `SetMainCallback2(CB2_InitBattle)` is called directly. `gBattleScripting.specialTrainerBattleType` is also assigned at the top of the function from `gSpecialVar_0x8004`; setting it explicitly here is belt-and-suspenders and harmless.

- [ ] **Step 2: Add the return callback near the top of the file (after includes)**

```c
extern void CB2_InitChampionsMenu(void); // from rogue_champions.c

void CB2_ChampionsBattleEnd(void)
{
    // gBattleOutcome was published into gSpecialVar_Result by
    // ReturnFromBattleToOverworld; rogue_champions reads gBattleOutcome
    // for the result screen, so just hand control to its result handler.
    Champions_OnBattleEnd();
}
```

- [ ] **Step 3: Declare the new symbols**

In `include/battle_tower.h` (or wherever `DoSpecialTrainerBattle` is declared) add:
```c
void CB2_ChampionsBattleEnd(void);
```
And in `include/rogue_champions.h` add:
```c
void Champions_OnBattleEnd(void); // shows result screen, then returns to menu
```

- [ ] **Step 4: Build (will fail to link until 1.4 defines `Champions_OnBattleEnd`)**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles `battle_tower.c`; link may fail with undefined `Champions_OnBattleEnd` / `Champions_StartBattle` until Task 1.4. That's expected — proceed.

### Task 1.4: Hardcoded teams, launch, and result screen in `rogue_champions.c`

**Files:**
- Modify: `src/rogue_champions.c`

- [ ] **Step 1: Add includes and battle-launch + result code**

Add to the includes:
```c
#include "battle.h"
#include "battle_tower.h"
#include "pokemon.h"
#include "event_data.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/abilities.h"
#include "constants/species.h"
#include "constants/battle_frontier.h"
#include "rogue_controller.h"
```

Add a temporary hardcoded team builder, the launch function, and the result screen:

```c
// --- TEMPORARY hardcoded teams (replaced by Champions_GenerateTeam in M2) ---
static void BuildHardcodedMon(struct Pokemon *mon, u16 species, u16 item,
                              u16 m0, u16 m1, u16 m2, u16 m3, u8 ability, u8 nature)
{
    struct RoguePokemonCompetitiveSet set;
    struct RoguePokemonCompetitiveSetRules rules;
    u8 i;
    u8 iv = 31;

    memset(&set, 0, sizeof(set));
    memset(&rules, 0, sizeof(rules));

    CreateMon(mon, species, 50, USE_RANDOM_IVS, FALSE, 0, OT_ID_RANDOM_NO_SHINY, 0);
    for (i = 0; i < NUM_STATS; i++)
        SetMonData(mon, MON_DATA_HP_IV + i, &iv);

    set.moves[0] = m0; set.moves[1] = m1; set.moves[2] = m2; set.moves[3] = m3;
    set.heldItem = item;
    set.ability = ability;
    set.nature = nature;

    Rogue_ApplyMonCompetitiveSet(mon, 50, &set, &rules);
    CalculateMonStats(mon);
}

static void BuildHardcodedTeams(void)
{
    u8 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        ZeroMonData(&gPlayerParty[i]);
        ZeroMonData(&gEnemyParty[i]);
    }

    // Player: 4 mons, one Mega.
    BuildHardcodedMon(&gPlayerParty[0], SPECIES_VENUSAUR, ITEM_VENUSAURITE,
        MOVE_SLUDGE_BOMB, MOVE_GIGA_DRAIN, MOVE_PROTECT, MOVE_SLEEP_POWDER, ABILITY_OVERGROW, NATURE_MODEST);
    BuildHardcodedMon(&gPlayerParty[1], SPECIES_GARCHOMP, ITEM_LIFE_ORB,
        MOVE_EARTHQUAKE, MOVE_DRAGON_CLAW, MOVE_PROTECT, MOVE_ROCK_SLIDE, ABILITY_ROUGH_SKIN, NATURE_JOLLY);
    BuildHardcodedMon(&gPlayerParty[2], SPECIES_ROTOM_HEAT, ITEM_SITRUS_BERRY,
        MOVE_OVERHEAT, MOVE_THUNDERBOLT, MOVE_PROTECT, MOVE_NASTY_PLOT, ABILITY_LEVITATE, NATURE_TIMID);
    BuildHardcodedMon(&gPlayerParty[3], SPECIES_AMOONGUSS, ITEM_LEFTOVERS,
        MOVE_SPORE, MOVE_RAGE_POWDER, MOVE_POLLEN_PUFF, MOVE_PROTECT, ABILITY_REGENERATOR, NATURE_CALM);

    // Opponent: 4 mons, one Mega.
    BuildHardcodedMon(&gEnemyParty[0], SPECIES_GARDEVOIR, ITEM_GARDEVOIRITE,
        MOVE_PSYCHIC, MOVE_DAZZLING_GLEAM, MOVE_PROTECT, MOVE_TRICK_ROOM, ABILITY_TRACE, NATURE_MODEST);
    BuildHardcodedMon(&gEnemyParty[1], SPECIES_LANDORUS_THERIAN, ITEM_ASSAULT_VEST,
        MOVE_EARTHQUAKE, MOVE_ROCK_SLIDE, MOVE_U_TURN, MOVE_SUPERPOWER, ABILITY_INTIMIDATE, NATURE_ADAMANT);
    BuildHardcodedMon(&gEnemyParty[2], SPECIES_HEATRAN, ITEM_SHUCA_BERRY,
        MOVE_HEAT_WAVE, MOVE_EARTH_POWER, MOVE_PROTECT, MOVE_FLASH_CANNON, ABILITY_FLASH_FIRE, NATURE_MODEST);
    BuildHardcodedMon(&gEnemyParty[3], SPECIES_TYRANITAR, ITEM_CHOPLE_BERRY,
        MOVE_ROCK_SLIDE, MOVE_CRUNCH, MOVE_PROTECT, MOVE_EARTHQUAKE, ABILITY_SAND_STREAM, NATURE_ADAMANT);

    CalculatePlayerPartyCount();
    CalculateEnemyPartyCount();
}

void Champions_StartBattle(void)
{
    gChampionsModeActive = TRUE;
    gSpecialVar_0x8004 = SPECIAL_BATTLE_CHAMPIONS;
    DoSpecialTrainerBattle();
}

// --- Result screen ---
static void CB2_ResultScreen(void); // simple text + wait-for-A, then back to menu

void Champions_OnBattleEnd(void)
{
    gChampionsModeActive = FALSE;
    SetMainCallback2(CB2_ResultScreen);
}
```

- [ ] **Step 2: Implement a minimal result screen**

Add a simple result screen that prints WIN/LOSE/DRAW based on `gBattleOutcome` and returns to the menu on A. Reuse the same BG/window setup pattern as the menu (factor the BG/window init into a shared static `SetupBareScreen(void)` if convenient, or duplicate the `case 1`/`case 2` GPU setup). Minimal version:

```c
static const u8 sText_Win[]  = _("YOU WON!");
static const u8 sText_Lose[] = _("YOU LOST...");
static const u8 sText_Draw[] = _("IT WAS A DRAW.");

static void Task_ResultWaitA(u8 taskId)
{
    if (JOY_NEW(A_BUTTON))
    {
        FreeAllWindowBuffers();
        SetMainCallback2(CB2_InitChampionsMenu);
    }
}

static void CB2_ResultScreen(void)
{
    const u8 *msg;
    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        DmaClearLarge16(3, (void *)(VRAM), VRAM_SIZE, 0x1000);
        DmaClear32(3, OAM, OAM_SIZE);
        DmaClear16(3, PLTT, PLTT_SIZE);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sChampionsBgTemplates, ARRAY_COUNT(sChampionsBgTemplates));
        InitWindows(sChampionsWinTemplates);
        DeactivateAllTextPrinters();
        ResetPaletteFade();
        ResetTasks();
        ResetSpriteData();
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        ShowBg(0);
        ShowBg(1);
        gMain.state++;
        break;
    case 1:
        LoadPalette(GetTextWindowPalette(1), BG_PLTT_ID(1), PLTT_SIZE_4BPP);
        if (gBattleOutcome == B_OUTCOME_WON)       msg = sText_Win;
        else if (gBattleOutcome == B_OUTCOME_LOST) msg = sText_Lose;
        else                                       msg = sText_Draw;
        PutWindowTilemap(WIN_MENU);
        FillWindowPixelBuffer(WIN_MENU, PIXEL_FILL(1));
        AddTextPrinterParameterized(WIN_MENU, FONT_NORMAL, msg, 8, 1, TEXT_SKIP_DRAW, NULL);
        CopyWindowToVram(WIN_MENU, COPYWIN_FULL);
        CreateTask(Task_ResultWaitA, 0);
        SetVBlankCallback(VBlankCB);
        SetMainCallback2(MainCB2);
        break;
    }
}
```

`gBattleOutcome` and `B_OUTCOME_*` come from `battle.h` / `constants/battle.h` (already included).

- [ ] **Step 3: Wire the menu's "Battle" row to launch**

In `Task_MenuInput`, replace the empty `case CHAMPIONS_MENU_BATTLE:` body with:
```c
        case CHAMPIONS_MENU_BATTLE:
            BuildHardcodedTeams();
            Champions_StartBattle();
            return;
```
Add a forward declaration `static void BuildHardcodedTeams(void);` near the top if needed.

- [ ] **Step 4: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles and links cleanly now that `Champions_OnBattleEnd` / `Champions_StartBattle` are defined.

- [ ] **Step 5: Commit**

```bash
git add src/rogue_champions.c src/battle_tower.c include/battle_tower.h include/rogue_champions.h
git commit -m "Launch hardcoded Champions doubles battle with result screen"
```

### Task 1.5: Force-enable Mega in Champions mode

**Files:**
- Modify: `src/rogue_controller.c` (`IsMegaEvolutionEnabled` ~2780 and `AllowBattleGimics` ~6634)

- [ ] **Step 1: Include the header**

Ensure `#include "rogue_champions.h"` is present near the top of `src/rogue_controller.c`.

- [ ] **Step 2: Override in `IsMegaEvolutionEnabled`**

At the very top of `IsMegaEvolutionEnabled`, before the existing logic:
```c
    if (gChampionsModeActive)
        return TRUE;
```

- [ ] **Step 3: Override in `AllowBattleGimics`**

At the very top of `AllowBattleGimics`, before the existing logic:
```c
    if (gChampionsModeActive)
        return TRUE;
```
(Confirm the function name/return type at the call site; the investigation located it at `rogue_controller.c:6634`. If it takes args, keep them and just add the early return.)

- [ ] **Step 4: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles.

- [ ] **Step 5: Manual verification (the whole loop)**

Run the ROM. Boot → CHAMPIONS → A on "BATTLE" → a doubles battle starts with your 4 vs the AI's 4. Verify: it is a **double** battle (two of yours out at once), the AI takes turns, and you can Mega Evolve Venusaur (Mega option appears). Win or lose → result screen shows the correct outcome → A returns to the menu. Confirm you can immediately start another battle.

- [ ] **Step 6: Commit**

```bash
git add src/rogue_controller.c
git commit -m "Force-enable Mega Evolution in Champions mode"
```

### Task 1.6: Doubles + Mega sanity battle test

**Files:**
- Create: `test/battle/rogue_champions_doubles.c`

- [ ] **Step 1: Write the test (modeled on `test/battle/form_change/mega_evolution.c`)**

```c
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
```

- [ ] **Step 2: Run the test**

Run: `make check TESTS="Champions" -j$(sysctl -n hw.ncpu)`
Expected: PASS. (If the `SPECIES_VENUSAUR_MEGA` symbol differs in this expansion version, adjust to the correct mega-species constant — grep `SPECIES_VENUSAUR_MEGA` in `include/constants/species.h`.)

- [ ] **Step 3: Commit**

```bash
git add test/battle/rogue_champions_doubles.c
git commit -m "Add Champions doubles+mega sanity test"
```

---

## Milestone 2 — Meta data table + random symmetric team generation

**Outcome:** "Battle" now generates two random teams of 6 from a Champions-meta data table (Species Clause + Item Clause + level 50), then auto-uses the first 4 of each. Hardcoded teams are removed.

### Task 2.1: Define the data schema and a small seed roster

**Files:**
- Create: `include/rogue_champions_data.h`

- [ ] **Step 1: Write the schema + seed sets**

The seed roster must be large enough to draw 6 distinct species with 6 distinct items. Ship ~10–12 sets. Each set is fully self-contained (no dependence on the Rogue query engine).

```c
#ifndef GUARD_ROGUE_CHAMPIONS_DATA_H
#define GUARD_ROGUE_CHAMPIONS_DATA_H

#include "global.h"
#include "constants/species.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/abilities.h"
#include "constants/pokemon.h" // natures, stats

struct ChampionsMonSet
{
    u16 species;
    u16 heldItem;          // a Mega Stone here makes the mon a Mega
    u16 moves[MAX_MON_MOVES];
    u8  ability;
    u8  nature;
    u8  evs[NUM_STATS];    // HP, Atk, Def, SpAtk, SpDef, Speed
};

// Seed roster — Regulation M-A flavored. Expand in a later content pass.
// Keep every heldItem distinct enough that 6 random picks rarely collide;
// the generator enforces the Item Clause regardless.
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
```

Note: verify every `SPECIES_*`, `ITEM_*`, `MOVE_*`, `ABILITY_*`, `NATURE_*` symbol exists in this expansion build (grep `include/constants/`). Adjust any that differ (e.g. regional/expansion naming). The generator does not require the data to be perfect — only that the symbols compile and clauses can be satisfied.

- [ ] **Step 2: Build (header only — include it from a .c to compile-check)**

Temporarily `#include "rogue_champions_data.h"` in `src/rogue_champions.c`, then:
Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles. Fix any unknown symbols now.

- [ ] **Step 3: Commit**

```bash
git add include/rogue_champions_data.h
git commit -m "Add Champions meta data table (seed roster)"
```

### Task 2.2: Implement `Champions_GenerateTeam`

**Files:**
- Modify: `src/rogue_champions.c`

- [ ] **Step 1: Write the generator (Species Clause + Item Clause + level 50)**

```c
#include "rogue_champions_data.h"
#include "random.h"

static void BuildMonFromSet(struct Pokemon *mon, const struct ChampionsMonSet *s)
{
    struct RoguePokemonCompetitiveSet set;
    struct RoguePokemonCompetitiveSetRules rules;
    u8 i;
    u8 iv = 31;

    memset(&set, 0, sizeof(set));
    memset(&rules, 0, sizeof(rules));

    CreateMon(mon, s->species, 50, USE_RANDOM_IVS, FALSE, 0, OT_ID_RANDOM_NO_SHINY, 0);

    // Max IVs (VGC default), then competitive EVs from the set.
    for (i = 0; i < NUM_STATS; i++)
        SetMonData(mon, MON_DATA_HP_IV + i, &iv);
    for (i = 0; i < NUM_STATS; i++)
    {
        u8 ev = s->evs[i];
        SetMonData(mon, MON_DATA_HP_EV + i, &ev);
    }

    for (i = 0; i < MAX_MON_MOVES; i++)
        set.moves[i] = s->moves[i];
    set.heldItem = s->heldItem;
    set.ability = s->ability;
    set.nature = s->nature;

    Rogue_ApplyMonCompetitiveSet(mon, 50, &set, &rules);
    CalculateMonStats(mon); // refresh stats after EV/IV writes
}

void Champions_GenerateTeam(struct Pokemon *out6)
{
    u8 chosen[6];
    u8 count = 0;
    u8 attempts = 0;
    u8 i, j;

    // Sample 6 distinct sets that also have 6 distinct held items.
    while (count < 6 && attempts < 200)
    {
        u8 idx = Random() % CHAMPIONS_SET_COUNT;
        bool8 ok = TRUE;
        attempts++;

        for (i = 0; i < count; i++)
        {
            if (gChampionsSets[chosen[i]].species == gChampionsSets[idx].species)
                ok = FALSE; // Species Clause
            if (gChampionsSets[chosen[i]].heldItem == gChampionsSets[idx].heldItem)
                ok = FALSE; // Item Clause
        }
        if (ok)
            chosen[count++] = idx;
    }

    for (j = 0; j < 6; j++)
    {
        ZeroMonData(&out6[j]);
        if (j < count)
            BuildMonFromSet(&out6[j], &gChampionsSets[chosen[j]]);
    }
}
```

Note: `Random()` (from `random.h`) is the standard RNG; it's seeded at boot by `SeedRngWithVBlanks` (`src/main.c:118`). The `attempts` cap prevents an infinite loop if the table is too small to satisfy the clauses — see Task 2.4 for the debug assertion.

- [ ] **Step 2: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles.

- [ ] **Step 3: Commit**

```bash
git add src/rogue_champions.c
git commit -m "Implement Champions_GenerateTeam with Species/Item clauses"
```

### Task 2.3: Replace hardcoded teams with generation

**Files:**
- Modify: `src/rogue_champions.c`

- [ ] **Step 1: Swap the team build in the "Battle" path**

Replace the body that called `BuildHardcodedTeams()` so it generates two 6-mon teams and uses the first 4 of each (selection UI comes in Milestone 3). Add a helper:

```c
static void Champions_PrepareAutoTeams(void)
{
    struct Pokemon temp[6];
    u8 i;

    // Player: generate 6, keep first 4.
    Champions_GenerateTeam(temp);
    for (i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&gPlayerParty[i]);
    for (i = 0; i < 4; i++)
        CopyMon(&gPlayerParty[i], &temp[i], sizeof(struct Pokemon));

    // Opponent: generate 6, keep first 4.
    Champions_GenerateTeam(temp);
    for (i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&gEnemyParty[i]);
    for (i = 0; i < 4; i++)
        CopyMon(&gEnemyParty[i], &temp[i], sizeof(struct Pokemon));

    CalculatePlayerPartyCount();
    CalculateEnemyPartyCount();
}
```

In `Task_MenuInput`, change the battle case to:
```c
        case CHAMPIONS_MENU_BATTLE:
            Champions_PrepareAutoTeams();
            Champions_StartBattle();
            return;
```

Delete `BuildHardcodedTeams` and `BuildHardcodedMon` (no longer used).

- [ ] **Step 2: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles with no unused-function warnings for the deleted helpers.

- [ ] **Step 3: Manual verification**

Run the ROM. Boot → BATTLE several times. Each battle should feature different randomized teams of 4-a-side, all level 50, all with items/abilities/competitive moves, and Megas should be present and usable. No duplicate species or items within a team.

- [ ] **Step 4: Commit**

```bash
git add src/rogue_champions.c
git commit -m "Generate random symmetric Champions teams instead of hardcoded"
```

### Task 2.4: Debug assertion for team-gen invariants

**Files:**
- Modify: `src/rogue_champions.c`

- [ ] **Step 1: Add an invariant check used in debug builds**

After generating a team in `Champions_PrepareAutoTeams`, assert the clauses and level. Use `AGB_ASSERT` if available in this codebase (grep `AGB_ASSERT`); otherwise gate on `ROGUE_DEBUG` with a no-op fallback.

```c
#if defined(ROGUE_DEBUG)
static void Champions_AssertTeamValid(struct Pokemon *party, u8 n)
{
    u8 i, j;
    for (i = 0; i < n; i++)
    {
        u16 sp = GetMonData(&party[i], MON_DATA_SPECIES);
        u16 it = GetMonData(&party[i], MON_DATA_HELD_ITEM);
        u8 lvl = GetMonData(&party[i], MON_DATA_LEVEL);
        AGB_ASSERT(lvl == 50);
        for (j = i + 1; j < n; j++)
        {
            AGB_ASSERT(sp != GetMonData(&party[j], MON_DATA_SPECIES)); // Species Clause
            if (it != ITEM_NONE)
                AGB_ASSERT(it != GetMonData(&party[j], MON_DATA_HELD_ITEM)); // Item Clause
        }
    }
}
#else
#define Champions_AssertTeamValid(party, n) ((void)0)
#endif
```

Call `Champions_AssertTeamValid(gPlayerParty, 4)` after the player loop and `Champions_AssertTeamValid(gEnemyParty, 4)` after the enemy loop in `Champions_PrepareAutoTeams`.

- [ ] **Step 2: Build (debug) and run a few battles**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles; running several battles triggers no assertion failure.

- [ ] **Step 3: Commit**

```bash
git add src/rogue_champions.c
git commit -m "Assert Champions team invariants in debug builds"
```

---

## Milestone 3 — Pick-4 selection screen

**Outcome:** After "Battle", the player sees their generated 6 and chooses 4 (the first two picked lead). The AI keeps its first 4. This is the highest-effort task because the factory select screen is hardcoded to 3 and is frontier-coupled.

### Task 3.1: Clone the factory select screen into a Champions-owned copy

**Files:**
- Create: `src/rogue_champions_select.c` (copied from `src/battle_factory_screen.c`, select half only)

- [ ] **Step 1: Copy and strip**

Copy `src/battle_factory_screen.c` to `src/rogue_champions_select.c`. Then:
- Remove the **swap-screen** half (`sFactorySwapScreen`, `CB2_InitSwapScreen`, everything from the swap section ~line 131/2358 onward) — Champions only needs *select*.
- Rename the public entry `DoBattleFactorySelectScreen` → `Champions_DoSelectScreen` and `CB2_InitSelectScreen` → `CB2_ChampionsSelectScreen` (keep all the internal `Select_*` statics; they don't collide since this is a new translation unit, but rename the two file-scope entry points to avoid duplicate global symbols with the original file).
- Keep the sprite/task/window plumbing intact.

- [ ] **Step 2: Add a source of the 6 mons (replace `CreateFrontierFactorySelectableMons`)**

Add a file-scope pointer the menu fills before launching, and a builder that reads it instead of `gFacilityTrainerMons`/`gSaveBlock2Ptr->frontier.rentalMons`:

```c
// Set by rogue_champions.c before calling Champions_DoSelectScreen().
static struct Pokemon *sChampionsSourceMons; // points at an array of 6

static void Champions_CreateSelectableMons(void)
{
    u8 i;
    for (i = 0; i < SELECTABLE_MONS_COUNT; i++) // SELECTABLE_MONS_COUNT == 6
    {
        sFactorySelectScreen->mons[i].selectedId = 0;
        CopyMon(&sFactorySelectScreen->mons[i].monData, &sChampionsSourceMons[i], sizeof(struct Pokemon));
        sFactorySelectScreen->mons[i].monId = i; // index into source
    }
}
```

In `Select_InitMonsData` (the copy), replace the `CreateFrontierFactorySelectableMons(0)` / tent branch with a single call to `Champions_CreateSelectableMons()`.

- [ ] **Step 3: Build (will have unresolved references until 3.2/3.3)**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: may fail until count + result wiring are updated. Proceed to 3.2.

### Task 3.2: Change the selection count from 3 to 4

**Files:**
- Modify: `src/rogue_champions_select.c`

- [ ] **Step 1: Introduce a local count and replace `FRONTIER_PARTY_SIZE`**

At file scope:
```c
#define CHAMPIONS_PICK_COUNT 4
```
Replace every `FRONTIER_PARTY_SIZE` used by the *select* logic with `CHAMPIONS_PICK_COUNT`. Per the investigation these are at (original line refs) the selection-state comparisons and copy loop: the `> FRONTIER_PARTY_SIZE` end-condition in `Select_OptionRentDeselect` (orig ~1965), the bounds in `Select_HandleMonSelectionChange` (orig ~1418/1423), `Select_PrintSelectMonString` (orig ~1898), and `Select_CopyMonsToPlayerParty` (orig ~1814). Grep the file for `FRONTIER_PARTY_SIZE` and replace each occurrence in the kept code.

- [ ] **Step 2: Update the prompt strings**

`Select_PrintSelectMonString` hardcodes "FIRST/SECOND/THIRD" and "Are these THREE OK?". Extend to four. Add a `"FOURTH"` string and an "Are these FOUR OK?" string (define new `static const u8` strings near the other select strings) and index them by `selectingMonsState`.

- [ ] **Step 3: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles (link still pending result wiring in 3.3).

### Task 3.3: Emit selection order back to the caller (no frontier writes)

**Files:**
- Modify: `src/rogue_champions_select.c`
- Modify: `include/rogue_champions.h`

- [ ] **Step 1: Replace `Select_CopyMonsToPlayerParty`**

Rewrite it to (a) NOT touch `gSaveBlock2Ptr->frontier.*`, (b) write the chosen mons into `gPlayerParty` in selected order (first two = leads), and (c) set the player party count. `selectedId` is 1..4 in pick order.

```c
static void Champions_CopySelectedToPlayerParty(void)
{
    struct Pokemon ordered[CHAMPIONS_PICK_COUNT];
    u8 picked, i, j;

    for (picked = 0; picked < CHAMPIONS_PICK_COUNT; picked++)
        for (j = 0; j < SELECTABLE_MONS_COUNT; j++)
            if (sFactorySelectScreen->mons[j].selectedId == picked + 1)
            {
                CopyMon(&ordered[picked], &sFactorySelectScreen->mons[j].monData, sizeof(struct Pokemon));
                break;
            }

    for (i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&gPlayerParty[i]);
    for (i = 0; i < CHAMPIONS_PICK_COUNT; i++)
        CopyMon(&gPlayerParty[i], &ordered[i], sizeof(struct Pokemon));

    CalculatePlayerPartyCount();
}
```
Replace the call site (orig `Select_Task_Exit`, ~line 1495) to call `Champions_CopySelectedToPlayerParty()`.

- [ ] **Step 2: Replace `Select_AreSpeciesValid`**

Rewrite it to read species from `sFactorySelectScreen->mons[*].monData` instead of `gFacilityTrainerMons` (our source already enforces Species Clause, so this can simply compare `GetMonData(&...monData, MON_DATA_SPECIES)` between the candidate and already-selected mons, or just `return TRUE` since the generated team is already clause-valid). Simplest correct version: `return TRUE;`.

- [ ] **Step 3: Set the return callback**

Where the original called `SetMainCallback2(CB2_ReturnToFieldContinueScript)` (orig ~1517), change to a Champions return that proceeds to start the battle:
```c
    SetMainCallback2(CB2_ChampionsAfterSelect);
```
Declare `void CB2_ChampionsAfterSelect(void);` in `include/rogue_champions.h` and define it in `rogue_champions.c` (Task 3.4). Also add to the header:
```c
void Champions_DoSelectScreen(void);
void Champions_SetSelectSource(struct Pokemon *mons6); // sets sChampionsSourceMons
```
Implement `Champions_SetSelectSource` in `rogue_champions_select.c`:
```c
void Champions_SetSelectSource(struct Pokemon *mons6) { sChampionsSourceMons = mons6; }
```

- [ ] **Step 4: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles `rogue_champions_select.c`; link pending `CB2_ChampionsAfterSelect` (Task 3.4).

### Task 3.4: Wire the menu → selection → battle flow

**Files:**
- Modify: `src/rogue_champions.c`

- [ ] **Step 1: Hold the generated 6 + AI 6, launch selection, then battle**

```c
static struct Pokemon sPlayerSix[6];
static struct Pokemon sEnemySix[6];

static void Champions_AiPickFour(void)
{
    u8 i;
    for (i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&gEnemyParty[i]);
    for (i = 0; i < 4; i++) // heuristic: first 4
        CopyMon(&gEnemyParty[i], &sEnemySix[i], sizeof(struct Pokemon));
    CalculateEnemyPartyCount();
}

void CB2_ChampionsAfterSelect(void)
{
    // gPlayerParty already holds the player's chosen 4 (from the select screen).
    Champions_AiPickFour();
    Champions_StartBattle();
}
```

Change the menu "Battle" case to generate both teams, hand the player's 6 to the select screen, and launch it:
```c
        case CHAMPIONS_MENU_BATTLE:
            Champions_GenerateTeam(sPlayerSix);
            Champions_GenerateTeam(sEnemySix);
            Champions_SetSelectSource(sPlayerSix);
            Champions_DoSelectScreen();
            return;
```

Remove `Champions_PrepareAutoTeams` (replaced by the select flow). Keep the debug invariant assertions by calling `Champions_AssertTeamValid(sPlayerSix, 6)` / `(sEnemySix, 6)` right after generation.

- [ ] **Step 2: Add `#include`s and forward decls as needed**

Ensure `rogue_champions.c` includes nothing new beyond what's present; `Champions_DoSelectScreen` / `Champions_SetSelectSource` / `CB2_ChampionsAfterSelect` are declared in `rogue_champions.h`.

- [ ] **Step 3: Build**

Run: `make modern -j$(sysctl -n hw.ncpu)`
Expected: compiles and links.

- [ ] **Step 4: Manual verification (full intended experience)**

Run the ROM. Boot → BATTLE → the **selection screen** shows your 6 generated mons; pick 4 (prompts say FIRST/SECOND/THIRD/FOURTH, then "Are these FOUR OK?"). Confirm → doubles battle starts with your first two picks leading, vs the AI's 4. Win/lose → result → menu. Repeat to confirm fresh teams each time.

- [ ] **Step 5: Commit**

```bash
git add src/rogue_champions.c src/rogue_champions_select.c include/rogue_champions.h
git commit -m "Add pick-4 selection screen to Champions flow"
```

### Task 3.5: Ensure the new select source file is built

**Files:**
- Modify: build config if the Makefile does not auto-discover `src/*.c`.

- [ ] **Step 1: Confirm source discovery**

Check whether the Makefile globs `src/*.c` (most pret-based builds do via `$(wildcard src/*.c)`). Run a clean build:
Run: `rm -rf build && make modern -j$(sysctl -n hw.ncpu)`
Expected: `src/rogue_champions_select.c` is compiled (look for it in build output) and the ROM links. If it is NOT picked up, add it to the appropriate source list in `Makefile` (search the Makefile for how `src/rogue_controller.c` is referenced and follow that pattern).

- [ ] **Step 2: Commit (if Makefile changed)**

```bash
git add Makefile
git commit -m "Build rogue_champions_select.c"
```

---

## Self-review notes (for the implementer)

- **Spec coverage:** boot-to-menu (M0), random symmetric meta teams (M2), pick-4 with leads (M3), doubles + mega + result loop (M1), Species/Item clause + level 50 (M2.2/M2.4), small seed roster (M2.1), AI heuristic pick (M3.4). All spec sections map to tasks.
- **Symbol verification is part of the work:** species/item/move/ability/nature constants in `rogue_champions_data.h`, the mega species constant in the test, and `AllowBattleGimics`'s exact signature must be confirmed against this expansion version during implementation (each task notes where).
- **Biggest risk is Milestone 3** (factory-screen adaptation). If the clone proves too entangled during 3.1, fall back to a from-scratch minimal "show 6 boxes, A to toggle, START to confirm" screen using the same window/sprite helpers — but attempt the clone first, since it already renders mon summaries.
- **Release build:** if you later build with `RELEASE=1`, the `SPECIAL_BATTLE_CHAMPIONS` path is not debug-gated, so it works; only the `Champions_AssertTeamValid` checks compile out.
