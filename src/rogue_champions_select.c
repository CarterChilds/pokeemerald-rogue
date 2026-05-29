#include "global.h"
#include "main.h"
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
#include "sound.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "pokemon_summary_screen.h"
#include "item.h"
#include "data.h"
#include "battle_main.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/species.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "characters.h"
#include "rogue_champions.h"

// A clean, self-contained "pick 4 of your 6" selection screen. Shows the 6 mons
// in gPlayerParty (one row each), the player picks CHAMPIONS_PARTY_SIZE of them
// (pick order = battle order). On confirm gPlayerParty is reordered in place to the
// chosen 4 and `sOnConfirm` is run.

#define SELECT_WIN_TITLE 0
#define SELECT_WIN_LIST  1
#define SELECT_WIN_PANEL 2

// Row layout (must keep icon Y and text Y in sync).
#define ROW_FIRST_Y   24   // pixel Y of the first row's top
#define ROW_PITCH     24   // pixels between rows
#define ICON_X        16
#define ICON_Y_OFFSET 8     // icon vertical nudge to center on the row band
#define TEXT_X        40

// Left list extent. The detail panel lives to the right of this.
// List window: tiles 2..13 (16..111px). Panel window: tiles 15..29 (120..239px).
#define LIST_RIGHT_X  112   // pixel X where the list highlight band ends

static const struct BgTemplate sSelectBgTemplates[] =
{
    { .bg = 1, .charBaseIndex = 1, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 0, .charBaseIndex = 1, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0 },
};

static const struct WindowTemplate sSelectWinTemplates[] =
{
    { .bg = 1, .tilemapLeft = 2,  .tilemapTop = 1, .width = 26, .height = 2,  .paletteNum = 1, .baseBlock = 2     },
    { .bg = 0, .tilemapLeft = 2,  .tilemapTop = 2, .width = 12, .height = 18, .paletteNum = 1, .baseBlock = 0x36  },
    { .bg = 0, .tilemapLeft = 15, .tilemapTop = 3, .width = 15, .height = 16, .paletteNum = 1, .baseBlock = 0x10E },
    DUMMY_WIN_TEMPLATE
};

static const u8 sText_Header[] = _("PICK 4");
static const u8 sText_PickedPrefix[] = _("PICKED ");
static const u8 sText_Slash4[] = _("/4");
static const u8 sText_HeldPrefix[] = _("Item: ");
static const u8 sText_NoItem[] = _("Item: -");
static const u8 sText_Space[] = _(" ");

// EV stat labels in engine EV order: {HP, Atk, Def, Spe, SpA, SpD}.
static const u8 sText_EV_HP[]  = _("HP");
static const u8 sText_EV_Atk[] = _("Atk");
static const u8 sText_EV_Def[] = _("Def");
static const u8 sText_EV_Spe[] = _("Spe");
static const u8 sText_EV_SpA[] = _("SpA");
static const u8 sText_EV_SpD[] = _("SpD");
static const u8 *const sEvStatLabels[NUM_STATS] =
{
    sText_EV_HP, sText_EV_Atk, sText_EV_Def, sText_EV_Spe, sText_EV_SpA, sText_EV_SpD,
};
// MON_DATA_*_EV ids in the same engine EV order.
static const u8 sEvDataIds[NUM_STATS] =
{
    MON_DATA_HP_EV, MON_DATA_ATK_EV, MON_DATA_DEF_EV,
    MON_DATA_SPEED_EV, MON_DATA_SPATK_EV, MON_DATA_SPDEF_EV,
};

static MainCallback sOnConfirm;
static u8 sCursor;
static u8 sPickCount;
static u8 sPickOrder[CHAMPIONS_PARTY_SIZE]; // sPickOrder[k] = party index that is pick (k+1)
static u8 sIconSpriteIds[PARTY_SIZE];

static void CB2_InitSelect(void);
static void MainCB2(void);
static void VBlankCB(void);
static void DrawTitle(void);
static void DrawList(void);
static void DrawPanel(u8 cursorIndex);
static void HighlightRow(u8 index);
static void CreateMonIcons(void);
static void DestroyMonIcons(void);
static void Task_SelectFadeIn(u8 taskId);
static void Task_SelectInput(u8 taskId);
static void DoConfirm(void);

// Returns the 1-based pick position of party index `partyIdx`, or 0 if unpicked.
static u8 GetPickNumber(u8 partyIdx)
{
    u8 k;
    for (k = 0; k < sPickCount; k++)
    {
        if (sPickOrder[k] == partyIdx)
            return k + 1;
    }
    return 0;
}

void Champions_DoSelectScreen(MainCallback onConfirm)
{
    sOnConfirm = onConfirm;
    sCursor = 0;
    sPickCount = 0;
    SetMainCallback2(CB2_InitSelect);
}

static void CB2_InitSelect(void)
{
    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        DmaClearLarge16(3, (void *)(VRAM), VRAM_SIZE, 0x1000);
        DmaClear32(3, OAM, OAM_SIZE);
        DmaClear16(3, PLTT, PLTT_SIZE);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sSelectBgTemplates, ARRAY_COUNT(sSelectBgTemplates));
        InitWindows(sSelectWinTemplates);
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
    case 1:
        ResetPaletteFade();
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        gMain.state++;
        break;
    case 2:
        LoadPalette(GetTextWindowPalette(1), BG_PLTT_ID(1), PLTT_SIZE_4BPP);
        LoadMonIconPalettes();
        gMain.state++;
        break;
    case 3:
        PutWindowTilemap(SELECT_WIN_TITLE);
        PutWindowTilemap(SELECT_WIN_LIST);
        PutWindowTilemap(SELECT_WIN_PANEL);
        DrawTitle();
        DrawList();
        DrawPanel(0);
        CreateMonIcons();
        HighlightRow(0);
        gMain.state++;
        break;
    case 4:
    {
        CreateTask(Task_SelectFadeIn, 0);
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

// Title bar: static "PICK 4" on the left, live "PICKED n/4" on the right.
static void DrawTitle(void)
{
    u8 buffer[16];
    u8 *str = buffer;

    FillWindowPixelBuffer(SELECT_WIN_TITLE, PIXEL_FILL(1));
    AddTextPrinterParameterized(SELECT_WIN_TITLE, FONT_NORMAL, sText_Header, 8, 1, TEXT_SKIP_DRAW, NULL);

    str = StringCopy(str, sText_PickedPrefix);
    str = ConvertIntToDecimalStringN(str, sPickCount, STR_CONV_MODE_LEFT_ALIGN, 1);
    str = StringCopy(str, sText_Slash4);
    AddTextPrinterParameterized(SELECT_WIN_TITLE, FONT_NORMAL, buffer, 120, 1, TEXT_SKIP_DRAW, NULL);

    CopyWindowToVram(SELECT_WIN_TITLE, COPYWIN_FULL);
}

// Max species-name chars that fit in the (now narrow) list row text area.
#define LIST_NAME_MAX 9

static void DrawList(void)
{
    u8 i;
    u8 buffer[40];

    FillWindowPixelBuffer(SELECT_WIN_LIST, PIXEL_FILL(1));

    for (i = 0; i < PARTY_SIZE; i++)
    {
        u16 species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES);
        u8 *str = buffer;
        u8 pick;

        if (species == SPECIES_NONE)
            continue;

        pick = GetPickNumber(i);
        if (pick != 0)
            *str++ = pick + CHAR_0; // "1".."4"
        else
            *str++ = CHAR_HYPHEN;
        *str++ = CHAR_SPACE;
        *str = EOS;
        // Truncate long species names so they don't run into the panel.
        StringCopyN(str, GetSpeciesName(species), LIST_NAME_MAX);
        str[LIST_NAME_MAX] = EOS;

        AddTextPrinterParameterized(SELECT_WIN_LIST, FONT_SMALL_NARROW, buffer, TEXT_X - 4,
            (i * ROW_PITCH) + ROW_FIRST_Y - 16 + 4, TEXT_SKIP_DRAW, NULL);
    }

    CopyWindowToVram(SELECT_WIN_LIST, COPYWIN_FULL);
}

// Right-side detail panel: shows the full set of the highlighted mon, read live
// from gPlayerParty (not the data table). All strings are built on the stack.
#define PANEL_X       2
#define PANEL_LINE_H  11
static void DrawPanel(u8 cursorIndex)
{
    struct Pokemon *mon = &gPlayerParty[cursorIndex];
    u16 species = GetMonData(mon, MON_DATA_SPECIES);
    u8 buffer[64];
    u8 *str;
    u8 line = 0;
    u8 i;

    FillWindowPixelBuffer(SELECT_WIN_PANEL, PIXEL_FILL(1));

    if (species == SPECIES_NONE)
    {
        CopyWindowToVram(SELECT_WIN_PANEL, COPYWIN_FULL);
        return;
    }

    // Species name (header).
    AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, GetSpeciesName(species),
        PANEL_X, line * PANEL_LINE_H, TEXT_SKIP_DRAW, NULL);
    line++;

    // Held item: "Item: <item name>" (or "Item: -" when none).
    {
        u16 item = GetMonData(mon, MON_DATA_HELD_ITEM);
        if (item != ITEM_NONE)
        {
            str = StringCopy(buffer, sText_HeldPrefix);
            StringCopy(str, ItemId_GetName(item));
            AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, buffer,
                PANEL_X, line * PANEL_LINE_H, TEXT_SKIP_DRAW, NULL);
        }
        else
        {
            AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, sText_NoItem,
                PANEL_X, line * PANEL_LINE_H, TEXT_SKIP_DRAW, NULL);
        }
        line++;
    }

    // Ability name.
    AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, gAbilityNames[GetMonAbility(mon)],
        PANEL_X, line * PANEL_LINE_H, TEXT_SKIP_DRAW, NULL);
    line++;

    // Nature.
    AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, gNatureNamePointers[GetNature(mon)],
        PANEL_X, line * PANEL_LINE_H, TEXT_SKIP_DRAW, NULL);
    line++;

    // Compact EV summary: only nonzero EVs, e.g. "252Atk 252Spe 4HP".
    str = buffer;
    for (i = 0; i < NUM_STATS; i++)
    {
        u16 ev = GetMonData(mon, sEvDataIds[i]);
        if (ev == 0)
            continue;
        if (str != buffer)
            str = StringCopy(str, sText_Space);
        str = ConvertIntToDecimalStringN(str, ev, STR_CONV_MODE_LEFT_ALIGN, 3);
        str = StringCopy(str, sEvStatLabels[i]);
    }
    if (str == buffer)
    {
        *str++ = CHAR_HYPHEN;
        *str = EOS;
    }
    AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, buffer,
        PANEL_X, line * PANEL_LINE_H, TEXT_SKIP_DRAW, NULL);
    line++;

    // Moves (skip MOVE_NONE).
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u16 move = GetMonData(mon, MON_DATA_MOVE1 + i);
        if (move == MOVE_NONE)
            continue;
        buffer[0] = CHAR_HYPHEN;
        buffer[1] = CHAR_SPACE;
        StringCopy(&buffer[2], gMoveNames[move]);
        AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, buffer,
            PANEL_X, line * PANEL_LINE_H, TEXT_SKIP_DRAW, NULL);
        line++;
    }

    CopyWindowToVram(SELECT_WIN_PANEL, COPYWIN_FULL);
}

static void HighlightRow(u8 index)
{
    // The list window starts at tilemapTop=2 (=16px). Rows start at ROW_FIRST_Y.
    u16 top = (index * ROW_PITCH) + ROW_FIRST_Y - 4;
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(8, LIST_RIGHT_X));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(top, top + ROW_PITCH - 4));
}

static void CreateMonIcons(void)
{
    u8 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        u16 species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES);
        if (species == SPECIES_NONE)
        {
            sIconSpriteIds[i] = SPRITE_NONE;
            continue;
        }
        sIconSpriteIds[i] = CreateMonIcon(species, SpriteCallbackDummy, ICON_X,
            (i * ROW_PITCH) + ROW_FIRST_Y + ICON_Y_OFFSET, 0,
            GetMonData(&gPlayerParty[i], MON_DATA_PERSONALITY),
            GetMonGender(&gPlayerParty[i]));
    }
}

static void DestroyMonIcons(void)
{
    u8 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (sIconSpriteIds[i] != SPRITE_NONE)
        {
            FreeAndDestroyMonIconSprite(&gSprites[sIconSpriteIds[i]]);
            sIconSpriteIds[i] = SPRITE_NONE;
        }
    }
}

static void Task_SelectFadeIn(u8 taskId)
{
    if (!gPaletteFade.active)
        gTasks[taskId].func = Task_SelectInput;
}

static void TogglePick(u8 partyIdx)
{
    u8 pick = GetPickNumber(partyIdx);
    u8 k;

    if (pick != 0)
    {
        // Unpick: remove from sPickOrder, shift later entries down.
        for (k = pick - 1; k + 1 < sPickCount; k++)
            sPickOrder[k] = sPickOrder[k + 1];
        sPickCount--;
        PlaySE(SE_SELECT);
        DrawList();
        DrawTitle();
    }
    else if (sPickCount < CHAMPIONS_PARTY_SIZE)
    {
        sPickOrder[sPickCount++] = partyIdx;
        PlaySE(SE_SELECT);
        DrawList();
        DrawTitle();
    }
    else
    {
        PlaySE(SE_FAILURE);
    }
}

static void Task_SelectInput(u8 taskId)
{
    if (JOY_NEW(DPAD_UP) && sCursor > 0)
    {
        sCursor--;
        HighlightRow(sCursor);
        DrawPanel(sCursor);
        PlaySE(SE_SELECT);
    }
    else if (JOY_NEW(DPAD_DOWN) && sCursor < PARTY_SIZE - 1)
    {
        sCursor++;
        HighlightRow(sCursor);
        DrawPanel(sCursor);
        PlaySE(SE_SELECT);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        TogglePick(sCursor);
    }
    else if (JOY_NEW(START_BUTTON))
    {
        if (sPickCount == CHAMPIONS_PARTY_SIZE)
            DoConfirm();
        else
            PlaySE(SE_FAILURE);
    }
}

static void DoConfirm(void)
{
    struct Pokemon ordered[CHAMPIONS_PARTY_SIZE];
    u8 i, k;

    for (k = 0; k < CHAMPIONS_PARTY_SIZE; k++)
        CopyMon(&ordered[k], &gPlayerParty[sPickOrder[k]], sizeof(struct Pokemon));

    for (i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&gPlayerParty[i]);

    for (k = 0; k < CHAMPIONS_PARTY_SIZE; k++)
        CopyMon(&gPlayerParty[k], &ordered[k], sizeof(struct Pokemon));

    CalculatePlayerPartyCount();

    DestroyMonIcons();
    FreeMonIconPalettes();
    FreeAllWindowBuffers();

    SetMainCallback2(sOnConfirm);
}
