#ifndef LEVEL_LAYOUTS_H
#define LEVEL_LAYOUTS_H

#include "config.h"

/* 關卡佈局資料 — 由 level-design 團隊維護（src/levels/level_layouts.c）
 *
 * 每一關是 MAZE_ROWS 個字串，每個字串為迷宮的一列，
 * 長度必須恰好為 MAZE_COLS（21）個字元。
 *
 * 字元對照：
 *   #  牆壁
 *   .  空地（通道）
 *   K  鑰匙（解鎖目的地，每關恰好 1 個）
 *   +  加速道具
 *   -  減速道具
 *   P  主角起點（每關恰好 1 個）
 *   E  怪獸起點（每關恰好 1 個）
 *   D  目的地（持鑰匙後抵達即過關，每關恰好 1 個）
 */
extern const char *const *g_level_layouts[];
extern const int g_level_layout_count;

#endif /* LEVEL_LAYOUTS_H */
