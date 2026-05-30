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

// Row layout (icon Y, text Y, and the WIN0 highlight band are ALL derived from
// ROW_FIRST_Y/ROW_PITCH so they stay aligned). Mon icons are 32px tall and the OAM
// is center-anchored, so the icon CENTER is i*PITCH + ROW_FIRST_Y + ICON_Y_OFFSET
// (top = center-16, bottom = center+16). Tuned so all 6 rows are fully visible
// between the title (~y26) and the screen bottom (y160):
//   row 0 icon: center 40 -> top 24 (clears title), bottom 56
//   row 5 icon: center 140 -> top 124, bottom 156 (<=160, no clip)
// Pitch 20 < icon 32 means icons overlap ~12px, but that is transparent padding.
#define ROW_FIRST_Y   24   // pixel Y baseline of the first row
#define ROW_PITCH     20   // pixels between rows
#define ICON_X        16
#define ICON_Y_OFFSET 16    // icon-center offset from the row baseline
#define TEXT_X        24    // row text x (window-relative; -4 used below => screen ~x36)

// Left list extent. The detail panel lives to the right of this.
// List window: tiles 2..11 (16..95px). Panel left frame: col 13 (x104). Gap: col 12.
// Highlight band ends before the panel's left frame so they never touch.
#define LIST_RIGHT_X  100   // pixel X where the list highlight band ends

static const struct BgTemplate sSelectBgTemplates[] =
{
    { .bg = 1, .charBaseIndex = 1, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 0, .charBaseIndex = 1, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0 },
};

static const struct WindowTemplate sSelectWinTemplates[] =
{
    // Title: only spans the left area above the list (cols 2..13, frame col 1 & 14)
    // so neither its content ("PICK 4  n/4") nor its frame sits under the panel.
    { .bg = 1, .tilemapLeft = 2,  .tilemapTop = 1, .width = 12, .height = 2,  .paletteNum = 1, .baseBlock = 2     },
    // List: cols 2..11 (x16..95). Ends a full tile before the panel's left frame
    // (col 13) so truncated names can't run under the panel.
    { .bg = 0, .tilemapLeft = 2,  .tilemapTop = 2, .width = 10, .height = 18, .paletteNum = 1, .baseBlock = 0x36  },
    // Panel on BG1 (priority 0, NOT a BLDCNT darken target) so it renders bright like the
    // title bar. Shares charBaseIndex 1 with the other windows; baseBlock 0x10E sits above
    // the title (2..53) and list (54..269), so no char-VRAM collision. mapBaseIndex 30 (BG1).
    // width nudged 16->15 so the standard window frame's right border (drawn in the
    // cell just outside the content) lands on col 29 instead of off-screen col 30.
    { .bg = 1, .tilemapLeft = 14, .tilemapTop = 3, .width = 15, .height = 16, .paletteNum = 1, .baseBlock = 0x10E },
    DUMMY_WIN_TEMPLATE
};

// Themed backdrop: overwrites BG palette 0 color 0 (the screen backdrop) with a
// clean near-black charcoal so the bright framed windows pop. (A full gradient/scene
// background is planned for a later round and will replace this flat color.)
static const u16 sBackdropColor[] = { RGB(3, 3, 5) };

static const u8 sText_Header[] = _("PICK 4");
static const u8 sText_Slash4[] = _("/4");
static const u8 sText_HeldPrefix[] = _("Item: ");
static const u8 sText_NoItem[] = _("Item: -");

// Computed-stat labels and their MON_DATA ids, in the panel's display order:
// row0: HP, Atk | row1: Def, SpA | row2: SpD, Spe.
static const u8 sText_Stat_HP[]  = _("HP");
static const u8 sText_Stat_Atk[] = _("Atk");
static const u8 sText_Stat_Def[] = _("Def");
static const u8 sText_Stat_SpA[] = _("SpA");
static const u8 sText_Stat_SpD[] = _("SpD");
static const u8 sText_Stat_Spe[] = _("Spe");
static const u8 *const sStatLabels[NUM_STATS] =
{
    sText_Stat_HP, sText_Stat_Atk, sText_Stat_Def, sText_Stat_SpA, sText_Stat_SpD, sText_Stat_Spe,
};
static const u8 sStatDataIds[NUM_STATS] =
{
    MON_DATA_MAX_HP, MON_DATA_ATK, MON_DATA_DEF, MON_DATA_SPATK, MON_DATA_SPDEF, MON_DATA_SPEED,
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
        // Include OBJ in both window regions so the mon icon sprites are not gated
        // out (WIN0 enabled would otherwise hide all OBJ layers everywhere).
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0 | WININ_WIN0_BG1 | WININ_WIN0_OBJ);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0 | WINOUT_WIN01_BG1 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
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
        // Clear the sprite-palette tag table. We DMA-clear all palette RAM in case 0,
        // but ResetSpriteData does NOT free sprite-palette tags. Without this, any mon
        // icon palette tag still registered from the previous screen stays "allocated",
        // so LoadSpritePalette (called by LoadMonIconPalettes) skips reloading its color
        // data and the icons render from now-zeroed (solid black) palette RAM.
        FreeAllSpritePalettes();
        gMain.state++;
        break;
    case 2:
        LoadPalette(GetTextWindowPalette(1), BG_PLTT_ID(1), PLTT_SIZE_4BPP);
        // Standard window frame tiles + palette (palette 14, tiles at 0x214 — both
        // free here; the screen's own windows use palette 1 and baseBlocks <= 0x20D).
        LoadMessageBoxAndBorderGfx();
        // Themed backdrop: overwrite BG palette 0, color 0 (the screen backdrop).
        LoadPalette(sBackdropColor, BG_PLTT_ID(0) + 0, sizeof(sBackdropColor));
        LoadMonIconPalettes();
        gMain.state++;
        break;
    case 3:
        PutWindowTilemap(SELECT_WIN_TITLE);
        PutWindowTilemap(SELECT_WIN_LIST);
        PutWindowTilemap(SELECT_WIN_PANEL);
        // Frame the title and detail panel as bordered boxes. (The list window is
        // intentionally left unframed: it is full-height/edge-flush and its rows are
        // aligned to absolute-positioned icon sprites, so reframing it would clip the
        // bottom row / desync the icons.)
        DrawStdWindowFrame(SELECT_WIN_TITLE, FALSE);
        DrawStdWindowFrame(SELECT_WIN_PANEL, FALSE);
        DrawTitle();
        DrawList();
        DrawPanel(0);
        CreateMonIcons();
        HighlightRow(0);
        CopyBgTilemapBufferToVram(0);
        CopyBgTilemapBufferToVram(1);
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

// Title bar (now left-only, above the list): "PICK 4" then the live "n/4" counter
// right after it, both inside x8..x96 so neither sits under the detail panel.
static void DrawTitle(void)
{
    u8 buffer[16];
    u8 *str = buffer;

    FillWindowPixelBuffer(SELECT_WIN_TITLE, PIXEL_FILL(1));
    AddTextPrinterParameterized(SELECT_WIN_TITLE, FONT_NORMAL, sText_Header, 8, 1, TEXT_SKIP_DRAW, NULL);

    // Compact "n/4" counter just to the right of "PICK 4".
    str = ConvertIntToDecimalStringN(buffer, sPickCount, STR_CONV_MODE_LEFT_ALIGN, 1);
    str = StringCopy(str, sText_Slash4);
    AddTextPrinterParameterized(SELECT_WIN_TITLE, FONT_NORMAL, buffer, 64, 1, TEXT_SKIP_DRAW, NULL);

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

// Right-side detail panel on BG1 (bright). Shows the highlighted mon's set, read
// live from gPlayerParty. All strings are built on the stack. Every line shares the
// same left x (PANEL_X) for clean alignment; the stat grid uses fixed sub-columns.
#define PANEL_X        2     // common left margin for all lines
#define PANEL_LINE_H   11    // uniform line height
#define PANEL_GAP      5     // small gap inserted between groups
#define STAT_COL1_VAL  26    // x of the left-column stat value
#define STAT_COL2_LBL  62    // x of the right-column stat label
#define STAT_COL2_VAL  88    // x of the right-column stat value

static void PrintPanelStatCell(u8 labelX, u8 valX, u8 y, u8 statIndex, struct Pokemon *mon)
{
    u8 num[8];
    AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, sStatLabels[statIndex],
        labelX, y, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(num, GetMonData(mon, sStatDataIds[statIndex]), STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, num,
        valX, y, TEXT_SKIP_DRAW, NULL);
}

static void DrawPanel(u8 cursorIndex)
{
    struct Pokemon *mon = &gPlayerParty[cursorIndex];
    u16 species = GetMonData(mon, MON_DATA_SPECIES);
    u8 buffer[64];
    u8 y = 0;
    u8 i;

    FillWindowPixelBuffer(SELECT_WIN_PANEL, PIXEL_FILL(1));

    if (species == SPECIES_NONE)
    {
        CopyWindowToVram(SELECT_WIN_PANEL, COPYWIN_FULL);
        return;
    }

    // Held item: "Item: <name>" (or "Item: -" when none).
    {
        u16 item = GetMonData(mon, MON_DATA_HELD_ITEM);
        if (item != ITEM_NONE)
        {
            StringCopy(StringCopy(buffer, sText_HeldPrefix), ItemId_GetName(item));
            AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, buffer,
                PANEL_X, y, TEXT_SKIP_DRAW, NULL);
        }
        else
        {
            AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, sText_NoItem,
                PANEL_X, y, TEXT_SKIP_DRAW, NULL);
        }
        y += PANEL_LINE_H;
    }

    // Ability.
    AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, gAbilityNames[GetMonAbility(mon)],
        PANEL_X, y, TEXT_SKIP_DRAW, NULL);
    y += PANEL_LINE_H;

    // Nature.
    AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, gNatureNamePointers[GetNature(mon)],
        PANEL_X, y, TEXT_SKIP_DRAW, NULL);
    y += PANEL_LINE_H + PANEL_GAP;

    // Computed-stat grid, 2 columns x 3 rows:  HP/Atk, Def/SpA, SpD/Spe.
    // sStatLabels order is [HP, Atk, Def, SpA, SpD, Spe], so left=2i, right=2i+1.
    for (i = 0; i < 3; i++)
    {
        PrintPanelStatCell(PANEL_X,       STAT_COL1_VAL, y, i * 2,     mon); // HP, Def, SpD
        PrintPanelStatCell(STAT_COL2_LBL, STAT_COL2_VAL, y, i * 2 + 1, mon); // Atk, SpA, Spe
        y += PANEL_LINE_H;
    }
    y += PANEL_GAP;

    // Moves: plain names, all at the common left margin (skip MOVE_NONE).
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u16 move = GetMonData(mon, MON_DATA_MOVE1 + i);
        if (move == MOVE_NONE)
            continue;
        AddTextPrinterParameterized(SELECT_WIN_PANEL, FONT_SMALL_NARROW, gMoveNames[move],
            PANEL_X, y, TEXT_SKIP_DRAW, NULL);
        y += PANEL_LINE_H;
    }

    CopyWindowToVram(SELECT_WIN_PANEL, COPYWIN_FULL);
}

static void HighlightRow(u8 index)
{
    // Band brackets the row's text/icon, derived from the same pitch/baseline.
    u16 top = (index * ROW_PITCH) + ROW_FIRST_Y;
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(8, LIST_RIGHT_X));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(top, top + ROW_PITCH - 2));
}

// OAM affine matrix diagonal for a uniform shrink. Affine matrices map screen->texture,
// so the diagonal = 0x100 / scale: larger value = smaller sprite. 0x140 => scale 0x100/0x140
// = 0.8x, shrinking the 32px mon icon to ~25.6px (less pixelated than a harder shrink; the
// icons touch/overlap slightly at pitch 20, an accepted trade-off for clarity).
#define ICON_SCALE_MATRIX 0x140

// Shrink a freshly-created mon-icon sprite via hardware affine scaling. Mon icons carry
// their own affineAnims (a 1.0x bounce), which BeginAffineAnim/ContinueAffineAnim would
// otherwise apply every frame and clobber our matrix. We pin the anim engine off for this
// sprite (affineAnimBeginning=FALSE + affineAnimPaused=TRUE => ContinueAffineAnim returns
// early with delayCounter==0) and write the scale matrix directly. NORMAL mode is correct
// for a pure shrink (no corner clipping), and it keeps the icon centered in its old 32px
// box, so the visual center stays on the row baseline (no x/y nudge needed).
static void ShrinkIconSprite(u8 spriteId)
{
    struct Sprite *sprite = &gSprites[spriteId];
    u8 matrixNum = AllocOamMatrix();

    if (matrixNum == 0xFF)
        return; // out of matrix slots; leave the icon at full size rather than corrupt slot 0

    sprite->oam.affineMode = ST_OAM_AFFINE_NORMAL;
    sprite->oam.matrixNum = matrixNum;
    sprite->affineAnimBeginning = FALSE;
    sprite->affineAnimPaused = TRUE;
    SetOamMatrix(matrixNum, ICON_SCALE_MATRIX, 0, 0, ICON_SCALE_MATRIX);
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
        ShrinkIconSprite(sIconSpriteIds[i]);
    }
}

static void DestroyMonIcons(void)
{
    u8 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (sIconSpriteIds[i] != SPRITE_NONE)
        {
            struct Sprite *sprite = &gSprites[sIconSpriteIds[i]];
            if (sprite->oam.affineMode & ST_OAM_AFFINE_ON_MASK)
                FreeOamMatrix(sprite->oam.matrixNum);
            FreeAndDestroyMonIconSprite(sprite);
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
