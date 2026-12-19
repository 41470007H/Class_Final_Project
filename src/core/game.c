/*
 * game.c - 遊戲核心骨架
 *
 * 關卡載入支援 TILE_ENEMY_START('E')：
 * game_load_level() 掃描佈局中的 'E'，恰好 1 個時記錄為設計生成點；
 * 找不到或多於 1 個視為載入失敗（回傳 false）。
 *
 * 怪物生成保護機制：
 * - 載入後不立即生成怪物，先等待 3～5 秒的隨機延遲（換算為 tick），
 *   給予玩家準備時間。
 * - 生成時優先使用設計生成點 'E'（保留關卡設計意圖）；若 'E' 與玩家
 *   目前位置的距離不足 ENEMY_SAFE_SPAWN_DISTANCE，則隨機重選可行走
 *   圖塊，直到符合安全距離為止。
 * - 隨機重選超過 ENEMY_SPAWN_MAX_RETRIES 次時，退化為離玩家最遠的
 *   可行走圖塊，確保小型關卡也能正常生成（不會無限迴圈）。
 */
#include "game.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* 圖塊是否可行走（與 enemy.c 的判定一致） */
static bool tile_walkable(const Level *level, int x, int y)
{
    if (x < 0 || y < 0 || y >= level->height || x >= level->width) {
        return false;
    }
    char c = level->rows[y][x];
    return c == TILE_EMPTY || c == TILE_PLAYER_START || c == TILE_ENEMY_START;
}

static int chebyshev_distance(int ax, int ay, int bx, int by)
{
    int dx = abs(ax - bx);
    int dy = abs(ay - by);
    return dx > dy ? dx : dy;
}

/* 在關卡內隨機取一個可行走圖塊；回傳 false 表示圖塊皆不可行走 */
static bool pick_random_walkable_tile(const Level *level, int *out_x, int *out_y)
{
    for (int i = 0; i < ENEMY_SPAWN_MAX_RETRIES; i++) {
        int x = rand() % level->width;
        int y = rand() % level->height;
        if (tile_walkable(level, x, y)) {
            *out_x = x;
            *out_y = y;
            return true;
        }
    }
    return false;
}

/* 生成位置（x, y）與玩家目前位置的距離是否符合安全距離 */
static bool spawn_position_is_safe(const Game *game, int x, int y)
{
    return chebyshev_distance(x, y, game->player_x, game->player_y) >=
           ENEMY_SAFE_SPAWN_DISTANCE;
}

/*
 * 以安全位置生成怪物：
 * 1. 設計生成點 'E' 符合安全距離 → 直接生成（保留關卡設計）；
 * 2. 否則隨機重選可行走圖塊，直到符合安全距離；
 * 3. 隨機重選耗盡 → 退化為離玩家最遠的可行走圖塊。
 */
static void spawn_enemy_safely(Game *game)
{
    const Level *level = &game->level;

    /* 1. 設計生成點已足夠安全 */
    if (spawn_position_is_safe(game, game->enemy_start_x, game->enemy_start_y)) {
        enemy_spawn(&game->enemy, game->enemy_start_x, game->enemy_start_y);
        return;
    }

    /* 2. 隨機重選生成位置，直到符合安全距離 */
    for (int i = 0; i < ENEMY_SPAWN_MAX_RETRIES; i++) {
        int rx = 0;
        int ry = 0;
        if (!pick_random_walkable_tile(level, &rx, &ry)) {
            break;
        }
        if (spawn_position_is_safe(game, rx, ry)) {
            enemy_spawn(&game->enemy, rx, ry);
            return;
        }
    }

    /* 3. 後備：離玩家最遠的可行走圖塊（小型關卡保底） */
    int best_x = -1;
    int best_y = -1;
    int best_dist = -1;
    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            if (!tile_walkable(level, x, y)) {
                continue;
            }
            int dist = chebyshev_distance(x, y, game->player_x, game->player_y);
            if (dist > best_dist) {
                best_dist = dist;
                best_x = x;
                best_y = y;
            }
        }
    }
    if (best_x >= 0) {
        enemy_spawn(&game->enemy, best_x, best_y);
    }
    /* 'E' 與 'P' 皆為可行走圖塊，正常關卡必有結果；
     * 若真的找不到任何可行走圖塊，則維持未生成狀態。 */
}

bool game_load_level(Game *game, const Level *level)
{
    if (game == NULL || level == NULL || level->rows == NULL ||
        level->height <= 0 || level->width <= 0) {
        return false;
    }

    /* 隨機數種子只初始化一次，確保每次啟動程式的生成延遲不同 */
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }

    game->level = *level;
    game->tick = 0;
    game->enemy.active = false;
    game->enemy_spawned = false;

    /* 掃描 TILE_ENEMY_START('E')：每關恰好 1 個，僅記錄設計生成點，
     * 實際生成延後到 game_update() 的生成倒數結束時執行 */
    int found = 0;
    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            if (level->rows[y][x] == TILE_ENEMY_START) {
                found++;
                game->enemy_start_x = x;
                game->enemy_start_y = y;
            }
        }
    }
    if (found != 1) {
        game->enemy.active = false;
        fprintf(stderr,
                "[game] 關卡必須恰好包含 1 個 '%c'（TILE_ENEMY_START），實際找到 %d 個\n",
                (char)TILE_ENEMY_START, found);
        return false;
    }

    /* 掃描玩家起點 'P'：取第一個 */
    game->player_x = -1;
    game->player_y = -1;
    for (int y = 0; y < level->height && game->player_x < 0; y++) {
        for (int x = 0; x < level->width; x++) {
            if (level->rows[y][x] == TILE_PLAYER_START) {
                game->player_x = x;
                game->player_y = y;
                break;
            }
        }
    }
    if (game->player_x < 0) {
        fprintf(stderr, "[game] 關卡缺少玩家起點 '%c'\n", (char)TILE_PLAYER_START);
        return false;
    }

    /* 初始化生成延遲：隨機 3～5 秒（換算為 tick），
     * 每次載入／重新開始都會重新計算，給予玩家準備時間 */
    unsigned int delay_range =
        ENEMY_SPAWN_DELAY_MAX_TICKS - ENEMY_SPAWN_DELAY_MIN_TICKS + 1;
    game->spawn_timer =
        ENEMY_SPAWN_DELAY_MIN_TICKS + (unsigned int)(rand() % delay_range);

    return true;
}

void game_update(Game *game)
{
    if (game == NULL) {
        return;
    }
    game->tick++;

    /* 生成延遲倒數：等待 3～5 秒（換算為 tick）後才生成第一批怪物 */
    if (!game->enemy_spawned) {
        if (game->spawn_timer > 0) {
            game->spawn_timer--;
        }
        if (game->spawn_timer == 0) {
            spawn_enemy_safely(game);
            game->enemy_spawned = true;
        }
    }

    /* 怪獸 AI 移動與碰撞判定（尚未生成時 enemy_update 內部會跳過） */
    enemy_update(&game->enemy, &game->level, game->player_x, game->player_y);
    if (enemy_hits_player(&game->enemy, game->player_x, game->player_y)) {
        /* TODO: 玩家受擊處置（骨架版本僅標記，不實作完整遊戲邏輯） */
    }
}