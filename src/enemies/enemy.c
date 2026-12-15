/*
 * enemy.c - 迷宮怪獸 AI 實作
 *
 * 行為概要：
 * - 玩家在切比雪夫距離 ENEMY_SIGHT_RANGE 以內 → CHASE（BFS 尋路朝玩家移動，
 *   玩家不可達時退化為貪心縮短距離）。
 * - 否則 → PATROL（隨機選擇可行走方向，避免回頭）。
 * - 每 move_interval 個 tick 才移動一步；四面皆牆時原地不動。
 */
#include "enemies/enemy.h"

#include <stdlib.h>

#define ENEMY_SIGHT_RANGE       5 /* 追擊觸發距離（切比雪夫距離） */
#define ENEMY_DEFAULT_INTERVAL  3 /* 預設每 3 個 tick 移動一步 */

/* 方向位移表，索引對應 EnemyDirection */
static const struct {
    int dx;
    int dy;
} DIR_DELTA[] = {
    { 0,  0 }, /* DIR_NONE */
    { 0, -1 }, /* DIR_UP */
    { 0,  1 }, /* DIR_DOWN */
    { -1, 0 }, /* DIR_LEFT */
    { 1,  0 }, /* DIR_RIGHT */
};

static bool level_is_walkable(const Level *level, int x, int y)
{
    if (level == NULL || x < 0 || y < 0 || y >= level->height || x >= level->width) {
        return false;
    }
    char c = level->rows[y][x];
    return c == TILE_EMPTY || c == TILE_PLAYER_START || c == TILE_ENEMY_START;
}

static int chebyshev_distance(int ax, int ay, int bx, int by)
{
    int dx = abs(ax - bx);
    int dy = abs(ay - by);
    return dx > dy ? dx : dy;
}

static EnemyDirection opposite_direction(EnemyDirection d)
{
    switch (d) {
    case DIR_UP:    return DIR_DOWN;
    case DIR_DOWN:  return DIR_UP;
    case DIR_LEFT:  return DIR_RIGHT;
    case DIR_RIGHT: return DIR_LEFT;
    default:        return DIR_NONE;
    }
}

void enemy_spawn(Enemy *enemy, int x, int y)
{
    if (enemy == NULL) {
        return;
    }
    enemy->x = x;
    enemy->y = y;
    enemy->dir = DIR_NONE;
    enemy->state = ENEMY_STATE_PATROL;
    enemy->active = true;
    enemy->move_interval = ENEMY_DEFAULT_INTERVAL;
    enemy->move_timer = enemy->move_interval;
}

/*
 * BFS 尋路：計算從怪獸位置朝玩家移動的第一步方向。
 * 玩家不可達（或記憶體配置失敗）時回傳 DIR_NONE。
 */
static EnemyDirection bfs_next_step(const Enemy *enemy, const Level *level,
                                    int player_x, int player_y)
{
    const int w = level->width;
    const int h = level->height;
    const int size = w * h;

    int *prev_dir = (int *)malloc((size_t)size * sizeof(*prev_dir));
    bool *visited = (bool *)calloc((size_t)size, sizeof(*visited));
    int *queue = (int *)malloc((size_t)size * sizeof(*queue));
    if (prev_dir == NULL || visited == NULL || queue == NULL) {
        free(prev_dir);
        free(visited);
        free(queue);
        return DIR_NONE;
    }

    const int start = enemy->y * w + enemy->x;
    const int target = player_y * w + player_x;
    int head = 0;
    int tail = 0;
    queue[tail++] = start;
    visited[start] = true;

    EnemyDirection result = DIR_NONE;
    while (head < tail) {
        const int cur = queue[head++];
        if (cur == target) {
            /* 沿 BFS 樹回溯：找到「從起點出發的第一步」方向 */
            int cell = cur;
            while (cell != start) {
                const EnemyDirection d = (EnemyDirection)prev_dir[cell];
                const int prev = cell - DIR_DELTA[d].dy * w - DIR_DELTA[d].dx;
                if (prev == start) {
                    result = d;
                    break;
                }
                cell = prev;
            }
            break;
        }
        const int cx = cur % w;
        const int cy = cur / w;
        for (int i = 0; i < 4; i++) {
            const EnemyDirection d = (EnemyDirection)(i + 1);
            const int nx = cx + DIR_DELTA[d].dx;
            const int ny = cy + DIR_DELTA[d].dy;
            if (!level_is_walkable(level, nx, ny)) {
                continue;
            }
            const int nidx = ny * w + nx;
            if (visited[nidx]) {
                continue;
            }
            visited[nidx] = true;
            prev_dir[nidx] = (int)d;
            queue[tail++] = nidx;
        }
    }

    free(prev_dir);
    free(visited);
    free(queue);
    return result;
}

/*
 * 選擇下一步方向：
 * - CHASE：BFS 尋路朝玩家移動；不可達時退化為貪心縮短距離。
 * - PATROL：隨機挑可行走方向，優先不回頭。
 * 回傳 DIR_NONE 表示無路可走。
 */
static EnemyDirection choose_direction(const Enemy *enemy, const Level *level,
                                       int player_x, int player_y)
{
    static const EnemyDirection candidates[] = { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };
    const int candidate_count = (int)(sizeof(candidates) / sizeof(candidates[0]));

    /* 追擊：BFS 尋路優先，不可達時貪心縮短距離 */
    if (enemy->state == ENEMY_STATE_CHASE) {
        EnemyDirection step = bfs_next_step(enemy, level, player_x, player_y);
        if (step != DIR_NONE) {
            return step;
        }
        EnemyDirection best = DIR_NONE;
        int best_dist = 0;
        for (int i = 0; i < candidate_count; i++) {
            EnemyDirection d = candidates[i];
            int nx = enemy->x + DIR_DELTA[d].dx;
            int ny = enemy->y + DIR_DELTA[d].dy;
            if (!level_is_walkable(level, nx, ny)) {
                continue;
            }
            int dist = chebyshev_distance(nx, ny, player_x, player_y);
            if (best == DIR_NONE || dist < best_dist) {
                best = d;
                best_dist = dist;
            }
        }
        if (best != DIR_NONE) {
            return best;
        }
        /* 追擊但無可行方向（死路）：落入巡邏邏輯找活路 */
    }

    /* 巡邏：先排除回頭方向，無其他選擇時才允許回頭 */
    EnemyDirection options[4];
    int count = 0;
    EnemyDirection avoid = opposite_direction(enemy->dir);
    for (int pass = 0; pass < 2 && count == 0; pass++) {
        for (int i = 0; i < candidate_count; i++) {
            EnemyDirection d = candidates[i];
            if (pass == 0 && d == avoid) {
                continue;
            }
            if (level_is_walkable(level, enemy->x + DIR_DELTA[d].dx,
                                     enemy->y + DIR_DELTA[d].dy)) {
                options[count++] = d;
            }
        }
    }
    if (count == 0) {
        return DIR_NONE;
    }
    return options[rand() % count];
}

void enemy_update(Enemy *enemy, const Level *level, int player_x, int player_y)
{
    if (enemy == NULL || !enemy->active || level == NULL) {
        return;
    }

    /* AI 狀態切換：依與玩家的距離決定巡邏或追擊 */
    if (chebyshev_distance(enemy->x, enemy->y, player_x, player_y) <= ENEMY_SIGHT_RANGE) {
        enemy->state = ENEMY_STATE_CHASE;
    } else {
        enemy->state = ENEMY_STATE_PATROL;
    }

    /* 移動節流：每 move_interval 個 tick 走一步 */
    if (--enemy->move_timer > 0) {
        return;
    }
    enemy->move_timer = enemy->move_interval;

    EnemyDirection next = choose_direction(enemy, level, player_x, player_y);
    if (next == DIR_NONE) {
        return; /* 四面皆牆，原地不動 */
    }

    enemy->dir = next;
    enemy->x += DIR_DELTA[next].dx;
    enemy->y += DIR_DELTA[next].dy;
}

bool enemy_hits_player(const Enemy *enemy, int player_x, int player_y)
{
    return enemy != NULL && enemy->active &&
           enemy->x == player_x && enemy->y == player_y;
}
