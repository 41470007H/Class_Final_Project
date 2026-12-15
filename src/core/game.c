/*
 * game.c - 遊戲核心骨架
 *
 * 關卡載入支援 TILE_ENEMY_START('E')：
 * game_load_level() 掃描佈局中的 'E'，恰好 1 個時生成怪獸；
 * 找不到或多於 1 個視為載入失敗（回傳 false）。
 */
#include "game.h"

#include <stdio.h>

bool game_load_level(Game *game, const Level *level)
{
    if (game == NULL || level == NULL || level->rows == NULL ||
        level->height <= 0 || level->width <= 0) {
        return false;
    }

    game->level = *level;
    game->tick = 0;
    game->enemy.active = false;

    /* 掃描 TILE_ENEMY_START('E')：每關恰好 1 個 */
    int found = 0;
    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            if (level->rows[y][x] == TILE_ENEMY_START) {
                found++;
                enemy_spawn(&game->enemy, x, y);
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

    return true;
}

void game_update(Game *game)
{
    if (game == NULL) {
        return;
    }
    game->tick++;

    /* 怪獸 AI 移動與碰撞判定 */
    enemy_update(&game->enemy, &game->level, game->player_x, game->player_y);
    if (enemy_hits_player(&game->enemy, game->player_x, game->player_y)) {
        /* TODO: 玩家受擊處置（骨架版本僅標記，不實作完整遊戲邏輯） */
    }
}
