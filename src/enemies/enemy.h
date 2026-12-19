/*
 * enemy.h - 迷宮怪獸 AI（enemy-ai 團隊移植版）
 *
 * 契約摘要：
 * - 每關恰好 1 隻怪獸，起點以 'E'（TILE_ENEMY_START）標記。
 * - 怪獸以 tile 為單位移動，不可穿牆（其餘圖塊皆可通行）。
 * - AI 狀態：PATROL（巡邏）／CHASE（追擊）。
 * - 命中判定：怪獸所在圖塊與主角中心點所在圖塊相同（由 game 層判定）。
 *
 * 與 origin/feat/enemy-ai 原版差異（適配重構後架構）：
 * - 關卡參數由舊版 const Level *（字元網格）改為 LevelData（TileType 網格）。
 * - 移動節流由「每 N 個 tick」改為 dt 秒數累計（ENEMY_STEP_INTERVAL 秒一步）。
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
    float step_interval; /* 每幾秒移動一步 */
    float move_timer;    /* 移動計時器（秒，累加 dt 達 step_interval 即走一步） */
} Enemy;

/* 在 (x, y)（tile 座標）生成一隻作用中的怪獸 */
void enemy_spawn(Enemy *enemy, int x, int y);

/*
 * 更新怪獸 AI 與移動（每幀呼叫一次，dt 為秒）。
 * level:          目前關卡（碰撞判定用）
 * player_tile_x/y: 主角中心點所在圖塊座標（追擊判定與命中比對用）
 */
void enemy_update(Enemy *enemy, const LevelData *level,
                  int player_tile_x, int player_tile_y, float dt);

/* 怪獸是否與主角重疊（命中判定：tile 座標相同） */
bool enemy_hits_player(const Enemy *enemy, int player_tile_x, int player_tile_y);

#endif /* ENEMY_H */