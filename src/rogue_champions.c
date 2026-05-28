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
            // Milestone 1 wires this to the battle flow.
            break;
        }
    }
}
