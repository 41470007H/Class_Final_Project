/*
 * enemy.h - 迷宮怪獸（取代原本的「幽靈」設定）
 *
 * 契約摘要：
 * - 每關恰好 1 隻怪獸，起點以 'E'（TILE_ENEMY_START）標記。
 * - 怪獸以 tile 為單位移動，不可穿牆。
 * - AI 狀態：PATROL（巡邏）／CHASE（追擊）。
 * - 與玩家座標重疊時視為命中（由 game_update() 判定）。
 */
#ifndef ENEMY_H
#define ENEMY_H

#include <stdbool.h>

#include "core/level.h"

/* AI 狀態 */
typedef enum {
    ENEMY_STATE_PATROL = 0, /* 巡邏：玩家不在視線範圍內時四處移動 */
    ENEMY_STATE_CHASE,      /* 追擊：玩家進入視線範圍後直追 */
} EnemyState;

/* 移動方向（tile 步進） */
typedef enum {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
} EnemyDirection;

typedef struct Enemy {
    int x;               /* 目前座標（tile 單位） */
    int y;
    EnemyDirection dir;  /* 目前移動方向 */
    EnemyState state;    /* AI 狀態 */
    bool active;         /* false = 未生成／已移除 */
    int move_interval;   /* 每幾個 tick 移動一步 */
    int move_timer;      /* 移動計時器（tick 倒數） */
} Enemy;

/* 在 (x, y) 生成一隻作用中的怪獸 */
void enemy_spawn(Enemy *enemy, int x, int y);

/*
 * 更新怪獸 AI 與移動（每 tick 呼叫一次）。
 * level:      關卡（碰撞判定用）
 * player_x/y: 玩家座標（追擊判定用）
 */
void enemy_update(Enemy *enemy, const Level *level, int player_x, int player_y);

/* 怪獸是否與玩家重疊（命中判定） */
bool enemy_hits_player(const Enemy *enemy, int player_x, int player_y);

#endif /* ENEMY_H */
