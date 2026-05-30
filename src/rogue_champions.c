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
#include "string_util.h"
#include "save.h"
#include "load_save.h"
#include "new_game.h"
#include "sound.h"
#include "gba/m4a_internal.h"
#include "constants/rgb.h"
#include "battle.h"
#include "battle_tower.h"
#include "pokemon.h"
#include "item.h"
#include "event_data.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/abilities.h"
#include "constants/species.h"
#include "constants/battle_frontier.h"
#include "random.h"
#include "gba/isagbprint.h"
#include "rogue_controller.h"
#include "rogue_save.h"
#include "rogue_champions.h"
#include "rogue_champions_data.h"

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
static void CB2_ResultScreen(void);
#if defined(ROGUE_DEBUG)
static void Champions_AssertTeamValid(struct Pokemon *party, u8 n);
#else
#define Champions_AssertTeamValid(party, n) ((void)0)
#endif

static const u8 sText_DefaultPlayerName[] = _("PLAYER");

static void ChampionsMenu_RunInit(void)
{
    SetSaveBlocksPointers(GetSaveBlocksPointersBaseOffset());
    RogueSave_UpdatePointers();
    ResetMenuAndMonGlobals();
    Save_ResetSaveCounters();
    // We don't care about persistence for a battle sim; always set defaults so
    // options (text speed, sound, battle scene) are sane and text renders.
    Sav2_ClearSetDefault();
    // Sav2_ClearSetDefault zeroes the player name without an EOS terminator. Any
    // battle text that expands the player's trainer name (e.g. the Mega Evolution
    // "...reacting to {name}'s Mega Ring!" message) would otherwise read past the
    // buffer and hang the text printer, so set a real terminated name here.
    StringCopy(gSaveBlock2Ptr->playerName, sText_DefaultPlayerName);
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
            Champions_GenerateTeam(gPlayerParty);
            Champions_GenerateTeam(gEnemyParty);
            CalculatePlayerPartyCount();
            CalculateEnemyPartyCount();
            Champions_AssertTeamValid(gPlayerParty, PARTY_SIZE);
            Champions_AssertTeamValid(gEnemyParty, PARTY_SIZE);
            Champions_DoSelectScreen(CB2_ChampionsAfterSelect);
            return;
        }
    }
}

static void BuildMonFromSet(struct Pokemon *mon, const struct ChampionsMonSet *s)
{
    struct RoguePokemonCompetitiveSet set;
    struct RoguePokemonCompetitiveSetRules rules;
    u8 i;
    u8 iv = 31;

    memset(&set, 0, sizeof(set));
    memset(&rules, 0, sizeof(rules));

    CreateMon(mon, s->species, 50, USE_RANDOM_IVS, FALSE, 0, OT_ID_RANDOM_NO_SHINY, 0);

    for (i = 0; i < NUM_STATS; i++)
        SetMonData(mon, MON_DATA_HP_IV + i, &iv);

    // ChampionsMonSet.evs is in Showdown order { HP, Atk, Def, SpAtk, SpDef, Speed },
    // but the MON_DATA_*_EV enum (= STAT_*) order is { HP, Atk, Def, Speed, SpAtk, SpDef }.
    // Map index-by-index so the spreads land on the intended stats.
    {
        static const u8 sEvSlotToStat[NUM_STATS] =
        {
            STAT_HP, STAT_ATK, STAT_DEF, STAT_SPATK, STAT_SPDEF, STAT_SPEED,
        };
        for (i = 0; i < NUM_STATS; i++)
        {
            u8 ev = s->evs[i];
            SetMonData(mon, MON_DATA_HP_EV + sEvSlotToStat[i], &ev);
        }
    }

    for (i = 0; i < MAX_MON_MOVES; i++)
        set.moves[i] = s->moves[i];
    set.heldItem = s->heldItem;
    set.ability = s->ability;
    set.nature = s->nature;

    rules.skipMoves = TRUE; // we set the exact authored moves ourselves below

    Rogue_ApplyMonCompetitiveSet(mon, 50, &set, &rules);

    // Force the exact 4 authored moves (SetMonMoveSlot also sets correct PP).
    {
        u8 zero = 0;
        u8 mi;
        SetMonData(mon, MON_DATA_PP_BONUSES, &zero);
        for (mi = 0; mi < MAX_MON_MOVES; mi++)
            SetMonMoveSlot(mon, s->moves[mi], mi);
    }

    CalculateMonStats(mon); // refresh stats after EV/IV writes
}

void Champions_GenerateTeam(struct Pokemon *out6)
{
    u8 chosen[6];
    u8 count = 0;
    u8 attempts = 0;
    u8 i, j;

    while (count < 6 && attempts < 200)
    {
        u8 idx = Random() % CHAMPIONS_SET_COUNT;
        bool8 ok = TRUE;
        attempts++;

        for (i = 0; i < count; i++)
        {
            if (gChampionsSets[chosen[i]].species == gChampionsSets[idx].species)
                ok = FALSE;
            if (gChampionsSets[chosen[i]].heldItem == gChampionsSets[idx].heldItem)
                ok = FALSE;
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
            AGB_ASSERT(sp != GetMonData(&party[j], MON_DATA_SPECIES));
            if (it != ITEM_NONE)
                AGB_ASSERT(it != GetMonData(&party[j], MON_DATA_HELD_ITEM));
        }
    }
}
#endif

void CB2_ChampionsAfterSelect(void)
{
    u8 i;
    // AI heuristic: keep the first CHAMPIONS_PARTY_SIZE of its generated 6.
    for (i = CHAMPIONS_PARTY_SIZE; i < PARTY_SIZE; i++)
        ZeroMonData(&gEnemyParty[i]);
    CalculateEnemyPartyCount();
    Champions_StartBattle();
}

void Champions_StartBattle(void)
{
    gChampionsModeActive = TRUE;
    // The player's in-battle Mega trigger (CanMegaEvolve) requires the Mega Ring
    // in the bag; our boot-to-menu battles start with an empty bag, so grant it.
    if (!CheckBagHasItem(ITEM_MEGA_RING, 1))
        AddBagItem(ITEM_MEGA_RING, 1);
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
        // Coming out of a battle the palette's faded buffer is left black, so fade
        // in from black (rebuilding it from the loaded palette) like the menu does;
        // without this the result screen renders fully black.
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_BLACK);
        SetVBlankCallback(VBlankCB);
        SetMainCallback2(MainCB2);
        gMain.state++;
        break;
    }
}
