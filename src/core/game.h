/*
 * game.h - 遊戲核心（骨架）
 *
 * 負責關卡載入（含 TILE_ENEMY_START 怪獸生成）與每 tick 的
 * 怪獸移動、AI 更新與碰撞判定。
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

#include "level.h"
#include "enemies/enemy.h"

typedef struct Game {
    Level level;
    Enemy enemy;   /* 每關恰好 1 隻怪獸 */
    int player_x;  /* 玩家座標（tile 單位） */
    int player_y;
    unsigned int tick;
} Game;

/*
 * 載入關卡：掃描佈局中的 TILE_ENEMY_START('E') 生成怪獸。
 * 每關必須恰好 1 個 'E'（以及 1 個 'P' 玩家起點），否則回傳 false。
 */
bool game_load_level(Game *game, const Level *level);

/* 每 tick 更新：怪獸移動、AI 狀態與碰撞判定 */
void game_update(Game *game);

#endif /* GAME_H */
