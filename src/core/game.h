/*
 * game.h - 遊戲核心（骨架）
 *
 * 負責關卡載入（含 TILE_ENEMY_START 怪獸生成）與每 tick 的
 * 怪獸移動、AI 更新與碰撞判定。
 *
 * 怪物生成保護機制：
 * - 關卡載入後不立即生成怪物，等待 3～5 秒的隨機延遲
 *   （依 GAME_TICKS_PER_SECOND 換算為 tick）才生成第一批怪物。
 * - 生成時檢查與玩家目前位置的距離：設計生成點 'E' 若距離玩家
 *   不足 ENEMY_SAFE_SPAWN_DISTANCE，則隨機重選可行走圖塊，
 *   直到符合安全距離為止。
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

#include "level.h"
#include "enemies/enemy.h"

/* Tick 速率：主迴圈應以此速率呼叫 game_update()，
 * 用於將真實時間（秒）換算為 tick。 */
#define GAME_TICKS_PER_SECOND 10u

/* 怪物生成延遲：遊戲開始後隨機等待 3～5 秒才生成第一批怪物 */
#define ENEMY_SPAWN_DELAY_MIN_SECONDS 3u
#define ENEMY_SPAWN_DELAY_MAX_SECONDS 5u
#define ENEMY_SPAWN_DELAY_MIN_TICKS \
    (ENEMY_SPAWN_DELAY_MIN_SECONDS * GAME_TICKS_PER_SECOND)
#define ENEMY_SPAWN_DELAY_MAX_TICKS \
    (ENEMY_SPAWN_DELAY_MAX_SECONDS * GAME_TICKS_PER_SECOND)

/* 安全生成距離：怪物生成時與玩家目前位置（切比雪夫距離）
 * 至少須相距此格數；大於追擊視線範圍，避免生成後立刻被追擊。 */
#define ENEMY_SAFE_SPAWN_DISTANCE 6

/* 生成位置隨機重選次數上限；超過後退化為離玩家最遠的可行走圖塊 */
#define ENEMY_SPAWN_MAX_RETRIES 100

typedef struct Game {
    Level level;
    Enemy enemy;   /* 每關恰好 1 隻怪獸 */
    int player_x;  /* 玩家座標（tile 單位） */
    int player_y;
    unsigned int tick;
    int enemy_start_x;        /* 設計生成點（'E' 圖塊）座標 */
    int enemy_start_y;
    unsigned int spawn_timer; /* 距離怪物生成的剩餘 tick 倒數 */
    bool enemy_spawned;       /* 怪物是否已生成 */
} Game;

/*
 * 載入關卡：掃描佈局中的 TILE_ENEMY_START('E') 生成怪獸。
 * 每關必須恰好 1 個 'E'（以及 1 個 'P' 玩家起點），否則回傳 false。
 */
bool game_load_level(Game *game, const Level *level);

/* 每 tick 更新：怪獸移動、AI 狀態與碰撞判定 */
void game_update(Game *game);

#endif /* GAME_H */
