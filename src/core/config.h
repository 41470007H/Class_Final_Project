#ifndef CONFIG_H
#define CONFIG_H

/* ===== 全域常數：所有模組共用 ===== */

/* 圖塊大小（像素） */
#define TILE_SIZE 24

/* 迷宮尺寸（欄 x 列） */
#define MAZE_COLS 21
#define MAZE_ROWS 19

/* 視窗尺寸（含底部 HUD 列） */
#define HUD_HEIGHT 48
#define WINDOW_WIDTH  (MAZE_COLS * TILE_SIZE)
#define WINDOW_HEIGHT (MAZE_ROWS * TILE_SIZE + HUD_HEIGHT)

/* 關卡數量 */
#define MAX_LEVELS 5

/* 主角基礎移動速度（像素/秒）— 預設值，player-system 團隊可調整 */
#define PLAYER_BASE_SPEED 120.0f

/* 道具效果參數 */
#define SPEED_UP_DURATION     5.0f   /* 加速效果持續秒數 */
#define SPEED_DOWN_DURATION   5.0f   /* 減速效果持續秒數 */
#define SPEED_UP_MULTIPLIER   1.6f   /* 加速倍率 */
#define SPEED_DOWN_MULTIPLIER 0.5f   /* 減速倍率 */

#endif /* CONFIG_H */
