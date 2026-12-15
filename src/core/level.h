/*
 * level.h - 關卡圖塊與佈局定義
 *
 * 關卡以字元矩陣表示，每個字元對應一種 TileType。
 * 迷宮怪獸起點以 'E'（TILE_ENEMY_START）標記，每關恰好 1 個。
 */
#ifndef LEVEL_H
#define LEVEL_H

/* 關卡圖塊（與字元佈局一一對應） */
typedef enum {
    TILE_EMPTY        = '.',  /* 空地：可行走 */
    TILE_WALL         = '#',  /* 牆壁：不可行走 */
    TILE_PLAYER_START = 'P',  /* 玩家起點（可行走） */
    TILE_ENEMY_START  = 'E',  /* 迷宮怪獸起點（可行走，每關恰好 1 個） */
} TileType;

/* 關卡佈局：列優先的字元矩陣 */
typedef struct Level {
    int width;
    int height;
    const char *const *rows; /* rows[y] 為第 y 列字串，長度 >= width */
} Level;

#endif /* LEVEL_H */
