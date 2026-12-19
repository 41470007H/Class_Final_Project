#include "game.h"
#include "render.h"
#include "input.h"
#include "config.h"
#include <string.h>
#include <stdio.h>

/* 主角碰撞盒每邊縮進像素：碰撞盒略小於圖塊，預留通道容錯，
 * 避免通過 1 格寬出入口／窄通道時因微小偏移卡牆（代價：貼牆時視覺輕微重疊）。 */
#define PLAYER_HITBOX_INSET 4.0f

/* =====================================================================
 * 核心遊戲邏輯（佔位版本）
 * - 主角以吃豆人造型繪製（render_player），可四向移動、與牆碰撞。
 * - 怪獸以 Ghost 造型繪製（render_enemy），目前為佔位靜止狀態。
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

    /* 尋找主角起點 P 與怪獸起點 E */
    game->player_x = TILE_SIZE;
    game->player_y = TILE_SIZE;
    game->player_dir = -1;
    game->enemy_x = TILE_SIZE;
    game->enemy_y = TILE_SIZE;
    for (r = 0; r < game->level.rows; r++) {
        for (c = 0; c < game->level.cols; c++) {
            if (game->level.tiles[r][c] == TILE_PLAYER_START) {
                game->player_x = (float)(c * TILE_SIZE);
                game->player_y = (float)(r * TILE_SIZE);
                game->level.tiles[r][c] = TILE_EMPTY; /* 起點標記轉為空地 */
            } else if (game->level.tiles[r][c] == TILE_ENEMY_START) {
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

    /* 軸向分離碰撞：先 X 後 Y，可沿牆滑行。
     * 碰撞盒使用「縮進後」的矩形（每邊內縮 PLAYER_HITBOX_INSET），
     * 讓主角在 1 格寬通道／出入口保有容錯，不會因微小偏移卡牆。 */
    {
        float hit_size = (float)TILE_SIZE - 2.0f * PLAYER_HITBOX_INSET;
        nx = game->player_x + dx * speed * dt;
        ny = game->player_y + dy * speed * dt;
        if (!rect_hits_wall(&game->level,
                            nx + PLAYER_HITBOX_INSET,
                            game->player_y + PLAYER_HITBOX_INSET, hit_size))
            game->player_x = nx;
        if (!rect_hits_wall(&game->level,
                            game->player_x + PLAYER_HITBOX_INSET,
                            ny + PLAYER_HITBOX_INSET, hit_size))
            game->player_y = ny;
    }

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
        /* 主角：吃豆人造型（依移動方向張口） */
        render_player(hdc, game->player_x, game->player_y, (float)TILE_SIZE,
                      (int)game->player_dir);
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