#include "game.h"
#include "render.h"
#include "input.h"
#include "config.h"
#include "ui/ui.h"
#include <string.h>
#include <stdio.h>

/* =====================================================================
 * 核心遊戲邏輯
 * - 主角邏輯已移入 src/player/（player_update / player_render）。
 * - 怪獸邏輯已移入 src/enemies/（enemy_update / enemy_hits_player），
 *   以 tile 座標移動；命中主角中心點所在圖塊即扣命並重開本關。
 * - 兩段式過關：先吃 K（鑰匙）解鎖，再走到 D（目的地）才過關；
 *   五關全破進入 VICTORY。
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
    game->key_collected = 0;

    /* 主角起點：由 player_spawn 尋找 P 並轉為空地 */
    player_spawn(&game->player, &game->level);

    /* 怪獸起點：尋找 E 並生成怪獸（起點標記轉為空地） */
    {
        int er = -1, ec = -1;
        for (r = 0; r < game->level.rows; r++) {
            for (c = 0; c < game->level.cols; c++) {
                if (game->level.tiles[r][c] == TILE_ENEMY_START) {
                    er = r;
                    ec = c;
                    game->level.tiles[r][c] = TILE_EMPTY; /* 起點標記轉為空地 */
                }
            }
        }
        enemy_spawn(&game->enemy, ec, er); /* level_load 已保證恰有 1 個 E */
    }

    /* 載入成功：進入 PLAYING 場景。
     * 修正：原本此處未設定 scene，導致 game_start() 的
     * 「if (scene != SCENE_MENU)」判斷恆為假，選單按 ENTER 無法開始遊戲。 */
    game->scene = SCENE_PLAYING;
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

    /* 兩段式過關判定（場景切換屬 game 層職責）：
     * - 吃到 K：只標記已解鎖，不切換場景。
     * - 已解鎖後走到 D：過關或全破。 */
    if (picked == TILE_KEY) {
        game->key_collected = 1;
    }
    else if (picked == TILE_DESTINATION && game->key_collected) {
        if (game->current_level + 1 >= level_count())
            game->scene = SCENE_VICTORY;
        else
            game->scene = SCENE_LEVEL_CLEAR;
    }

    /* 怪獸 AI 更新與命中判定（場景已於上方跳轉時不再更新） */
    if (game->scene == SCENE_PLAYING) {
        /* 主角中心點所在圖塊（與 player.c 的碰撞中心一致） */
        int ptx = (int)((game->player.x + TILE_SIZE * 0.5f) / TILE_SIZE);
        int pty = (int)((game->player.y + TILE_SIZE * 0.5f) / TILE_SIZE);

        enemy_update(&game->enemy, &game->level, ptx, pty, dt);

        if (enemy_hits_player(&game->enemy, ptx, pty)) {
            game->lives--;
            if (game->lives <= 0) {
                game->scene = SCENE_GAME_OVER;
            } else {
                /* 被命中處置：重載本關（重置主角、怪獸、道具與 key_collected） */
                game_load_level(game, game->current_level);
            }
        }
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

/* --- 繪製 ---
 * 場景文字／HUD 繪製已移至 src/ui/（ui_draw_* 系列函式）；
 * 此處只負責清背景、依場景呼叫 UI，並繪製迷宮與主角／怪獸。 */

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
        ui_draw_menu(hdc);
        break;

    case SCENE_PLAYING:
        render_maze(hdc, &game->level);
        /* 主角：吃豆人造型（邏輯與繪製見 src/player/） */
        player_render(&game->player, hdc);
        /* 怪獸：Ghost 造型（tile 座標轉像素，AI 邏輯見 src/enemies/） */
        render_enemy(hdc, (float)(game->enemy.x * TILE_SIZE),
                     (float)(game->enemy.y * TILE_SIZE), (float)TILE_SIZE);
        ui_draw_hud(hdc, game);
        break;

    case SCENE_LEVEL_CLEAR:
        render_maze(hdc, &game->level);
        ui_draw_level_clear(hdc);
        break;

    case SCENE_GAME_OVER:
        ui_draw_game_over(hdc);
        break;

    case SCENE_VICTORY:
        ui_draw_victory(hdc);
        break;
    }
}