#include "global.h"
#include "main.h"
#include "malloc.h"
#include "bg.h"
#include "gpu_regs.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "menu.h"
#include "window.h"
#include "save.h"
#include "load_save.h"
#include "new_game.h"
#include "sound.h"
#include "gba/m4a_internal.h"
#include "constants/rgb.h"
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

static void ChampionsMenu_RunInit(void);
static void MainCB2(void);
static void VBlankCB(void);
static void Task_MenuFadeIn(u8 taskId);
static void Task_MenuInput(u8 taskId);
static void DrawMenuRows(void);
static void HighlightRow(u8 index);
static void BuildHardcodedTeams(void);
static void CB2_ResultScreen(void);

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
        SetGpuReg(REG_OFFSET_WIN0H, 0);
        SetGpuReg(REG_OFFSET_WIN0V, 0);
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0 | WININ_WIN0_BG1);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0 | WINOUT_WIN01_BG1 | WINOUT_WIN01_CLR);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_DARKEN);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 4);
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
            BuildHardcodedTeams();
            Champions_StartBattle();
            return;
        }
    }
}

static void BuildHardcodedMon(struct Pokemon *mon, u16 species, u16 item,
                              u16 m0, u16 m1, u16 m2, u16 m3, u16 ability, u8 nature)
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

    // Player: 4 mons, one Mega (Venusaur).
    BuildHardcodedMon(&gPlayerParty[0], SPECIES_VENUSAUR, ITEM_VENUSAURITE,
        MOVE_SLUDGE_BOMB, MOVE_GIGA_DRAIN, MOVE_PROTECT, MOVE_SLEEP_POWDER, ABILITY_OVERGROW, NATURE_MODEST);
    BuildHardcodedMon(&gPlayerParty[1], SPECIES_GARCHOMP, ITEM_LIFE_ORB,
        MOVE_EARTHQUAKE, MOVE_DRAGON_CLAW, MOVE_PROTECT, MOVE_ROCK_SLIDE, ABILITY_ROUGH_SKIN, NATURE_JOLLY);
    BuildHardcodedMon(&gPlayerParty[2], SPECIES_ROTOM_HEAT, ITEM_SITRUS_BERRY,
        MOVE_OVERHEAT, MOVE_THUNDERBOLT, MOVE_PROTECT, MOVE_NASTY_PLOT, ABILITY_LEVITATE, NATURE_TIMID);
    BuildHardcodedMon(&gPlayerParty[3], SPECIES_AMOONGUSS, ITEM_LEFTOVERS,
        MOVE_SPORE, MOVE_RAGE_POWDER, MOVE_POLLEN_PUFF, MOVE_PROTECT, ABILITY_REGENERATOR, NATURE_CALM);

    // Opponent: 4 mons, one Mega (Gardevoir).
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

void Champions_OnBattleEnd(void)
{
    gChampionsModeActive = FALSE;
    SetMainCallback2(CB2_ResultScreen);
}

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
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDY, 0);
        SetGpuReg(REG_OFFSET_WININ, 0);
        SetGpuReg(REG_OFFSET_WINOUT, 0);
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
        gMain.state++;
        break;
    }
}
