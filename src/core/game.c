#include "game.h"
#include "render.h"
#include "input.h"
#include "config.h"
#include "ui/ui.h"
#include <string.h>
#include <stdio.h>

/* =====================================================================
 * 核心遊戲邏輯（佔位版本）
 * - 主角以「佔位方塊」呈現，可四向移動、與牆碰撞。
 * - 吃到 K（鑰匙）即過關；五關全破進入 VICTORY。
 * - player-system / enemy-system 團隊接手後可替換主角與怪獸邏輯。
 * ===================================================================== */

/* 判斷以像素座標 (x,y)、大小 size 的矩形是否撞上牆壁或越界 */
static int rect_hits_wall(const LevelData *level, float x, float y, float size)
{
    int c0 = (int)(x / TILE_SIZE);
    int r0 = (int)(y / TILE_SIZE);
    int c1 = (int)((x + size - 1) / TILE_SIZE);
    int r1 = (int)((y + size - 1) / TILE_SIZE);
    int r, c;

    for (r = r0; r <= r1; r++) {
        for (c = c0; c <= c1; c++) {
            if (r < 0 || r >= level->rows || c < 0 || c >= level->cols)
                return 1;
            if (level->tiles[r][c] == TILE_WALL)
                return 1;
        }
    }
    return 0;
}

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

    /* 尋找主角起點 P */
    game->player_x = TILE_SIZE;
    game->player_y = TILE_SIZE;
    game->player_dir = -1;
    for (r = 0; r < game->level.rows; r++) {
        for (c = 0; c < game->level.cols; c++) {
            if (game->level.tiles[r][c] == TILE_PLAYER_START) {
                game->player_x = (float)(c * TILE_SIZE);
                game->player_y = (float)(r * TILE_SIZE);
                game->level.tiles[r][c] = TILE_EMPTY; /* 起點標記轉為空地 */
            }
        }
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
    float speed, dx = 0.0f, dy = 0.0f, nx, ny;
    int pc, pr;

    if (game == NULL)
        return;

    /* 道具效果倒數（任何場景都更新，確保離開時正確清除） */
    item_update(&game->effect, dt);

    if (game->scene != SCENE_PLAYING)
        return;

    in = input_get();
    if (in->up)    dy -= 1.0f;
    if (in->down)  dy += 1.0f;
    if (in->left)  dx -= 1.0f;
    if (in->right) dx += 1.0f;

    speed = PLAYER_BASE_SPEED * item_speed_multiplier(&game->effect);

    /* 更新方向標記（供佔位繪圖與日後怪獸 AI 參考） */
    if (dx > 0)      game->player_dir = 3;
    else if (dx < 0) game->player_dir = 2;
    else if (dy > 0) game->player_dir = 1;
    else if (dy < 0) game->player_dir = 0;

    /* 軸向分離碰撞：先 X 後 Y，可沿牆滑行 */
    nx = game->player_x + dx * speed * dt;
    ny = game->player_y + dy * speed * dt;
    if (!rect_hits_wall(&game->level, nx, game->player_y, (float)TILE_SIZE))
        game->player_x = nx;
    if (!rect_hits_wall(&game->level, game->player_x, ny, (float)TILE_SIZE))
        game->player_y = ny;

    /* 偵測主角目前所在圖塊 */
    pc = (int)((game->player_x + TILE_SIZE * 0.5f) / TILE_SIZE);
    pr = (int)((game->player_y + TILE_SIZE * 0.5f) / TILE_SIZE);
    if (pc >= 0 && pc < game->level.cols && pr >= 0 && pr < game->level.rows) {
        TileType t = game->level.tiles[pr][pc];
        if (t == TILE_KEY) {
            game->level.tiles[pr][pc] = TILE_EMPTY;
            if (game->current_level + 1 >= level_count())
                game->scene = SCENE_VICTORY;
            else
                game->scene = SCENE_LEVEL_CLEAR;
        } else if (t == TILE_SPEED_UP) {
            item_apply(&game->effect, EFFECT_SPEED_UP, SPEED_UP_DURATION);
            game->level.tiles[pr][pc] = TILE_EMPTY;
        } else if (t == TILE_SPEED_DOWN) {
            item_apply(&game->effect, EFFECT_SPEED_DOWN, SPEED_DOWN_DURATION);
            game->level.tiles[pr][pc] = TILE_EMPTY;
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
 * 場景繪製已移至 src/ui/（ui_draw_* 系列函式）；
 * 此處只負責清背景、依場景呼叫 UI，並繪製迷宮與佔位主角。 */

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
        /* 佔位主角：黃色方塊 */
        render_block(hdc, game->player_x, game->player_y, (float)TILE_SIZE, RGB(255, 220, 0));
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