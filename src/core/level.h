#ifndef LEVEL_H
#define LEVEL_H

#include "config.h"

/* 圖塊類型：對應關卡佈局字元
 *   # 牆壁  . 空地  K 鑰匙  + 加速  - 減速  P 主角起點  E 怪獸起點  D 目的地 */
typedef enum {
    TILE_WALL = 0,
    TILE_EMPTY,
    TILE_KEY,
    TILE_SPEED_UP,
    TILE_SPEED_DOWN,
    TILE_PLAYER_START,
    TILE_ENEMY_START,
    TILE_DESTINATION
} TileType;

typedef struct {
    int cols;
    int rows;
    TileType tiles[MAZE_ROWS][MAZE_COLS];
} LevelData;

/* 載入指定索引（0 起算）的關卡到 out。
 * 成功回傳 0；索引無效或佈局格式錯誤回傳 -1。
 * 格式驗證：每關恰好 1 個 P、1 個 K、1 個 E、1 個 D。 */
int level_load(LevelData *out, int level_index);

/* 關卡總數 */
int level_count(void);

#endif /* LEVEL_H */
