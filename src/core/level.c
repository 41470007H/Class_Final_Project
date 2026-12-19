#include "level.h"
#include "level_layouts.h"
#include <string.h>

/* 字元 -> 圖塊類型 */
static TileType char_to_tile(char c)
{
    switch (c) {
    case '#': return TILE_WALL;
    case '.': return TILE_EMPTY;
    case 'K': return TILE_KEY;
    case '+': return TILE_SPEED_UP;
    case '-': return TILE_SPEED_DOWN;
    case 'P': return TILE_PLAYER_START;
    case 'E': return TILE_ENEMY_START;
    case 'D': return TILE_DESTINATION;
    default:  return TILE_EMPTY;
    }
}

int level_count(void)
{
    return g_level_layout_count;
}

int level_load(LevelData *out, int level_index)
{
    int r, c;
    int key_count = 0, player_count = 0, enemy_count = 0, dest_count = 0;
    const char *const *layout;

    if (out == NULL || level_index < 0 || level_index >= g_level_layout_count)
        return -1;

    layout = g_level_layouts[level_index];
    out->cols = MAZE_COLS;
    out->rows = MAZE_ROWS;

    for (r = 0; r < MAZE_ROWS; r++) {
        const char *row = layout[r];
        size_t len = strlen(row);

        /* 驗證：每列長度必須恰好 MAZE_COLS */
        if (len != (size_t)MAZE_COLS)
            return -1;

        for (c = 0; c < MAZE_COLS; c++) {
            TileType t = char_to_tile(row[c]);
            if (t == TILE_KEY) key_count++;
            else if (t == TILE_PLAYER_START) player_count++;
            else if (t == TILE_ENEMY_START) enemy_count++;
            else if (t == TILE_DESTINATION) dest_count++;
            out->tiles[r][c] = t;
        }
    }

    /* 驗證：每關恰好 1 把鑰匙、1 個主角起點、1 個怪獸起點、1 個目的地 */
    if (key_count != 1 || player_count != 1 || enemy_count != 1 || dest_count != 1)
        return -1;

    return 0;
}
