#include "game.h"
#include "render.h"
#include "input.h"
#include "config.h"
#include <string.h>
#include <stdio.h>

/* =====================================================================
 * 核心遊戲邏輯
 * - 主角邏輯已移入 src/player/（player_update / player_render）。
 * - 怪獸以 Ghost 造型繪製（render_enemy），目前為佔位靜止狀態。
 * - 吃到 K（鑰匙）即過關；五關全破進入 VICTORY。
 * - enemy-system 團隊接手後可替換怪獸邏輯。
 * ===================================================================== */

/* 載入指定關卡並把主角放到 P 起點 */
static void game_load_level(GameState *game, int index)
{
    int r, c;

    if (level_load(&game->level, index) != 0) {
        /* 佈局錯誤：直接回到選單，避免當機 */
        game->scene = SCENE_MENU;
        return;
    }

    game->current_level = index;
    item_reset(&game->effect);

    /* 主角起點：由 player_spawn 尋找 P 並轉為空地 */
    player_spawn(&game->player, &game->level);

    /* 怪獸起點：尋找 E 並轉為空地（佔位狀態，待 enemy-system 接手） */
    game->enemy_x = TILE_SIZE;
    game->enemy_y = TILE_SIZE;
    for (r = 0; r < game->level.rows; r++) {
        for (c = 0; c < game->level.cols; c++) {
            if (game->level.tiles[r][c] == TILE_ENEMY_START) {
                game->enemy_x = (float)(c * TILE_SIZE);
                game->enemy_y = (float)(r * TILE_SIZE);
                game->level.tiles[r][c] = TILE_EMPTY; /* 起點標記轉為空地 */
            }
        }
    }
}

void game_init(GameState *game)
{
    memset(game, 0, sizeof(*game));
    game->scene = SCENE_MENU;
    game->current_level = 0;
    game->lives = 3;
    item_reset(&game->effect);
}

/* 開始新遊戲（從選單呼叫） */
static void game_start(GameState *game)
{
    game->lives = 3;
    game_load_level(game, 0);
    if (game->scene != SCENE_MENU) /* 載入成功會維持 PLAYING */
        game->scene = SCENE_PLAYING;
}

void game_update(GameState *game, float dt)
{
    const InputState *in;
    TileType picked;

    if (game == NULL)
        return;

    /* 道具效果倒數（任何場景都更新，確保離開時正確清除） */
    item_update(&game->effect, dt);

    if (game->scene != SCENE_PLAYING)
        return;

    in = input_get();

    /* 主角移動、碰撞、拾取（+／- 道具由 player 內部呼叫 item_apply()） */
    picked = player_update(&game->player, &game->level, in, &game->effect, dt);

    /* 吃到鑰匙：過關或全破（場景切換屬 game 層職責） */
    if (picked == TILE_KEY) {
        if (game->current_level + 1 >= level_count())
            game->scene = SCENE_VICTORY;
        else
            game->scene = SCENE_LEVEL_CLEAR;
    }
}

void game_handle_key(GameState *game, int vk_code)
{
    if (game == NULL)
        return;

    switch (game->scene) {
    case SCENE_MENU:
        if (vk_code == VK_RETURN || vk_code == VK_SPACE)
            game_start(game);
        break;

    case SCENE_LEVEL_CLEAR:
        if (vk_code == VK_RETURN || vk_code == VK_SPACE) {
            game_load_level(game, game->current_level + 1);
            if (game->scene != SCENE_MENU)
                game->scene = SCENE_PLAYING;
        }
        break;

    case SCENE_GAME_OVER:
    case SCENE_VICTORY:
        if (vk_code == VK_RETURN || vk_code == VK_SPACE)
            game->scene = SCENE_MENU;
        break;

    case SCENE_PLAYING:
    default:
        break;
    }
}

/* --- 繪製 --- */

static void draw_center_text(HDC hdc, const char *text, int y, COLORREF color)
{
    SIZE sz;
    HFONT font = CreateFontA(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH, "Consolas");
    HFONT old = (HFONT)SelectObject(hdc, font);
    int prev_bg = SetBkMode(hdc, TRANSPARENT);
    COLORREF old_color = SetTextColor(hdc, color);

    GetTextExtentPoint32A(hdc, text, (int)strlen(text), &sz);
    TextOutA(hdc, (WINDOW_WIDTH - sz.cx) / 2, y, text, (int)strlen(text));

    SetTextColor(hdc, old_color);
    SetBkMode(hdc, prev_bg);
    SelectObject(hdc, old);
    DeleteObject(font);
}

static void draw_hud(HDC hdc, const GameState *game)
{
    char buf[128];
    HFONT font = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH, "Consolas");
    HFONT old = (HFONT)SelectObject(hdc, font);
    int prev_bg = SetBkMode(hdc, TRANSPARENT);
    COLORREF old_color = SetTextColor(hdc, RGB(255, 255, 255));

    /* HUD 底條 */
    {
        RECT hud = { 0, MAZE_ROWS * TILE_SIZE, WINDOW_WIDTH, WINDOW_HEIGHT };
        HBRUSH b = CreateSolidBrush(RGB(20, 20, 20));
        FillRect(hdc, &hud, b);
        DeleteObject(b);
    }

    sprintf_s(buf, sizeof(buf), "Level %d / %d   Lives: %d",
             game->current_level + 1, level_count(), game->lives);
    TextOutA(hdc, 8, MAZE_ROWS * TILE_SIZE + 6, buf, (int)strlen(buf));

    if (game->effect.type != EFFECT_NONE) {
        const char *label = (game->effect.type == EFFECT_SPEED_UP) ? "SPEED UP" : "SPEED DOWN";
        sprintf_s(buf, sizeof(buf), "%s  %.1fs", label, game->effect.remaining);
        TextOutA(hdc, 8, MAZE_ROWS * TILE_SIZE + 26, buf, (int)strlen(buf));
    }

    SetTextColor(hdc, old_color);
    SetBkMode(hdc, prev_bg);
    SelectObject(hdc, old);
    DeleteObject(font);
}

void game_render(GameState *game, HDC hdc)
{
    if (game == NULL || hdc == NULL)
        return;

    /* 清背景 */
    {
        RECT all = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
        HBRUSH bg = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(hdc, &all, bg);
        DeleteObject(bg);
    }

    switch (game->scene) {
    case SCENE_MENU:
        draw_center_text(hdc, "PACMAN MAZE", WINDOW_HEIGHT / 2 - 60, RGB(255, 215, 0));
        draw_center_text(hdc, "Press ENTER to Start", WINDOW_HEIGHT / 2, RGB(255, 255, 255));
        draw_center_text(hdc, "ESC to Quit", WINDOW_HEIGHT / 2 + 40, RGB(160, 160, 160));
        break;

    case SCENE_PLAYING:
        render_maze(hdc, &game->level);
        /* 主角：吃豆人造型（邏輯與繪製見 src/player/） */
        player_render(&game->player, hdc);
        /* 怪獸：Ghost 造型（佔位繪圖，無 AI 移動） */
        render_enemy(hdc, game->enemy_x, game->enemy_y, (float)TILE_SIZE);
        draw_hud(hdc, game);
        break;

    case SCENE_LEVEL_CLEAR:
        render_maze(hdc, &game->level);
        draw_center_text(hdc, "LEVEL CLEAR!", WINDOW_HEIGHT / 2 - 20, RGB(0, 255, 0));
        draw_center_text(hdc, "Press ENTER for next level", WINDOW_HEIGHT / 2 + 20, RGB(255, 255, 255));
        break;

    case SCENE_GAME_OVER:
        draw_center_text(hdc, "GAME OVER", WINDOW_HEIGHT / 2 - 20, RGB(255, 0, 0));
        draw_center_text(hdc, "Press ENTER to return", WINDOW_HEIGHT / 2 + 20, RGB(255, 255, 255));
        break;

    case SCENE_VICTORY:
        draw_center_text(hdc, "YOU WIN!", WINDOW_HEIGHT / 2 - 20, RGB(255, 215, 0));
        draw_center_text(hdc, "All 5 levels cleared", WINDOW_HEIGHT / 2 + 20, RGB(255, 255, 255));
        draw_center_text(hdc, "Press ENTER to return", WINDOW_HEIGHT / 2 + 60, RGB(160, 160, 160));
        break;
    }
}