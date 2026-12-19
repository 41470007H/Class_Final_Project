#include "ui/ui.h"
#include "core/config.h"
#include <stdio.h>
#include <string.h>

/* =====================================================================
 * UI 繪製實作（src/ui/）
 * - 所有文字以 GDI TextOutA 繪製，字型於函式內建立並釋放（避免洩漏）。
 * - 每個繪製函式皆還原 HDC 的字型／顏色／背景模式，不污染呼叫端。
 * ===================================================================== */

/* HUD 底條上緣 Y 座標（迷宮下方） */
#define HUD_TOP (MAZE_ROWS * TILE_SIZE)

/* 建立字型（高度、粗細、字型名稱） */
static HFONT ui_make_font(int height, int weight, const char *face)
{
    return CreateFontA(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       DEFAULT_QUALITY, DEFAULT_PITCH, face);
}

/* 在 (x, y) 繪製一行文字，使用指定字型與顏色；自動還原 GDI 狀態。
 * 回傳文字寬度（像素）。 */
static int ui_text_at(HDC hdc, const char *text, int x, int y,
                      HFONT font, COLORREF color)
{
    SIZE sz;
    HFONT old_font;
    COLORREF old_color;
    int prev_bg;

    if (hdc == NULL || text == NULL)
        return 0;

    old_font  = (HFONT)SelectObject(hdc, font);
    old_color = SetTextColor(hdc, color);
    prev_bg   = SetBkMode(hdc, TRANSPARENT);

    GetTextExtentPoint32A(hdc, text, (int)strlen(text), &sz);
    TextOutA(hdc, x, y, text, (int)strlen(text));

    SetTextColor(hdc, old_color);
    SetBkMode(hdc, prev_bg);
    SelectObject(hdc, old_font);

    return sz.cx;
}

/* 繪製水平置中的文字（以 WINDOW_WIDTH 為基準） */
static void ui_text_center(HDC hdc, const char *text, int y,
                           HFONT font, COLORREF color)
{
    SIZE sz;
    HFONT old_font;
    COLORREF old_color;
    int prev_bg, x;

    if (hdc == NULL || text == NULL)
        return;

    old_font  = (HFONT)SelectObject(hdc, font);
    old_color = SetTextColor(hdc, color);
    prev_bg   = SetBkMode(hdc, TRANSPARENT);

    GetTextExtentPoint32A(hdc, text, (int)strlen(text), &sz);
    x = (WINDOW_WIDTH - sz.cx) / 2;
    TextOutA(hdc, x, y, text, (int)strlen(text));

    SetTextColor(hdc, old_color);
    SetBkMode(hdc, prev_bg);
    SelectObject(hdc, old_font);
}

/* 填滿一個矩形色塊 */
static void ui_fill_rect(HDC hdc, int x, int y, int w, int h, COLORREF color)
{
    RECT rc = { x, y, x + w, y + h };
    HBRUSH brush = CreateSolidBrush(color);
    if (brush != NULL) {
        FillRect(hdc, &rc, brush);
        DeleteObject(brush);
    }
}

/* =====================================================================
 * HUD：關卡、生命、道具倒數
 * ===================================================================== */
void ui_draw_hud(HDC hdc, const GameState *game)
{
    char buf[128];
    HFONT font;
    int lives_x, i;

    if (hdc == NULL || game == NULL)
        return;

    /* HUD 底條背景 */
    ui_fill_rect(hdc, 0, HUD_TOP, WINDOW_WIDTH, HUD_HEIGHT, RGB(20, 20, 20));
    /* 底條上緣分隔線 */
    ui_fill_rect(hdc, 0, HUD_TOP, WINDOW_WIDTH, 2, RGB(80, 80, 200));

    font = ui_make_font(16, FW_NORMAL, "Consolas");
    if (font == NULL)
        return;

    /* 左側：關卡 */
    sprintf_s(buf, sizeof(buf), "Level %d / %d",
              game->current_level + 1, level_count());
    ui_text_at(hdc, buf, 8, HUD_TOP + 6, font, RGB(255, 255, 255));

    /* 中間：鑰匙狀態（兩段式過關：先取得 K 解鎖，再前往 D） */
    {
        const char *label = game->key_collected
                              ? "KEY OK -> Reach D"
                              : "Find key (K)";
        COLORREF color = game->key_collected
                           ? RGB(0, 255, 120) : RGB(150, 150, 150);
        ui_text_at(hdc, label, 140, HUD_TOP + 6, font, color);
    }

    /* 右側：生命（以黃色小方塊呈現，前置 "Lives" 文字） */
    {
        const char *label = "Lives";
        int label_w = (int)strlen(label) * 8; /* 粗估，僅供排版 */
        int box = 12, gap = 4;
        int total_w = label_w + 8 + game->lives * (box + gap);
        lives_x = WINDOW_WIDTH - 8 - total_w;

        ui_text_at(hdc, label, lives_x, HUD_TOP + 6, font, RGB(255, 255, 255));
        lives_x += label_w + 8;
        for (i = 0; i < game->lives; i++) {
            ui_fill_rect(hdc, lives_x + i * (box + gap), HUD_TOP + 8,
                         box, box, RGB(255, 220, 0));
        }
    }

    /* 下方：道具倒數（含進度條） */
    if (game->effect.type != EFFECT_NONE) {
        const char *label = (game->effect.type == EFFECT_SPEED_UP)
                              ? "SPEED UP" : "SPEED DOWN";
        COLORREF color = (game->effect.type == EFFECT_SPEED_UP)
                           ? RGB(0, 200, 255) : RGB(255, 80, 0);
        float ratio = 0.0f;

        sprintf_s(buf, sizeof(buf), "%s  %.1fs", label, game->effect.remaining);
        ui_text_at(hdc, buf, 8, HUD_TOP + 26, font, color);

        /* 進度條：依剩餘時間 / 總時間 縮放 */
        if (game->effect.duration > 0.0f)
            ratio = game->effect.remaining / game->effect.duration;
        if (ratio < 0.0f) ratio = 0.0f;
        if (ratio > 1.0f) ratio = 1.0f;

        ui_fill_rect(hdc, 150, HUD_TOP + 30, 200, 8, RGB(60, 60, 60));
        ui_fill_rect(hdc, 150, HUD_TOP + 30, (int)(200 * ratio), 8, color);
    }

    DeleteObject(font);
}

/* =====================================================================
 * 主選單
 * ===================================================================== */
void ui_draw_menu(HDC hdc)
{
    HFONT title, body;

    if (hdc == NULL)
        return;

    title = ui_make_font(36, FW_BOLD, "Consolas");
    body  = ui_make_font(18, FW_NORMAL, "Consolas");
    if (title == NULL || body == NULL) {
        if (title) DeleteObject(title);
        if (body)  DeleteObject(body);
        return;
    }

    ui_text_center(hdc, "PACMAN MAZE", WINDOW_HEIGHT / 2 - 80,
                   title, RGB(255, 215, 0));
    ui_text_center(hdc, "Press ENTER to Start", WINDOW_HEIGHT / 2 - 10,
                   body, RGB(255, 255, 255));
    ui_text_center(hdc, "ESC to Quit", WINDOW_HEIGHT / 2 + 30,
                   body, RGB(160, 160, 160));

    DeleteObject(title);
    DeleteObject(body);
}

/* =====================================================================
 * 過關／失敗／勝利畫面
 * ===================================================================== */
void ui_draw_level_clear(HDC hdc)
{
    HFONT title, body;

    if (hdc == NULL)
        return;

    title = ui_make_font(30, FW_BOLD, "Consolas");
    body  = ui_make_font(18, FW_NORMAL, "Consolas");
    if (title == NULL || body == NULL) {
        if (title) DeleteObject(title);
        if (body)  DeleteObject(body);
        return;
    }

    ui_text_center(hdc, "LEVEL CLEAR!", WINDOW_HEIGHT / 2 - 30,
                   title, RGB(0, 255, 0));
    ui_text_center(hdc, "Press ENTER for next level", WINDOW_HEIGHT / 2 + 20,
                   body, RGB(255, 255, 255));

    DeleteObject(title);
    DeleteObject(body);
}

void ui_draw_game_over(HDC hdc)
{
    HFONT title, body;

    if (hdc == NULL)
        return;

    title = ui_make_font(30, FW_BOLD, "Consolas");
    body  = ui_make_font(18, FW_NORMAL, "Consolas");
    if (title == NULL || body == NULL) {
        if (title) DeleteObject(title);
        if (body)  DeleteObject(body);
        return;
    }

    ui_text_center(hdc, "GAME OVER", WINDOW_HEIGHT / 2 - 30,
                   title, RGB(255, 0, 0));
    ui_text_center(hdc, "Press ENTER to return", WINDOW_HEIGHT / 2 + 20,
                   body, RGB(255, 255, 255));

    DeleteObject(title);
    DeleteObject(body);
}

void ui_draw_victory(HDC hdc)
{
    HFONT title, body, hint;

    if (hdc == NULL)
        return;

    title = ui_make_font(34, FW_BOLD, "Consolas");
    body  = ui_make_font(18, FW_NORMAL, "Consolas");
    hint  = ui_make_font(16, FW_NORMAL, "Consolas");
    if (title == NULL || body == NULL || hint == NULL) {
        if (title) DeleteObject(title);
        if (body)  DeleteObject(body);
        if (hint)  DeleteObject(hint);
        return;
    }

    ui_text_center(hdc, "YOU WIN!", WINDOW_HEIGHT / 2 - 50,
                   title, RGB(255, 215, 0));
    ui_text_center(hdc, "All 5 levels cleared", WINDOW_HEIGHT / 2 + 10,
                   body, RGB(255, 255, 255));
    ui_text_center(hdc, "Press ENTER to return", WINDOW_HEIGHT / 2 + 50,
                   hint, RGB(160, 160, 160));

    DeleteObject(title);
    DeleteObject(body);
    DeleteObject(hint);
}