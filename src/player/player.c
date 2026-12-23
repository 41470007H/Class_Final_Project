#include "player.h"
#include "core/config.h"
#include "core/render.h"
#include <string.h>

/* =====================================================================
 * 主角邏輯：Pac-Man 式四方向網格移動、碰撞、拾取與動畫計時。
 *
 * 移動模型：
 * - 角色以「格子」為單位移動：目前格子 (col,row) → 目標格子
 *   (tgt_col,tgt_row)，progress 由 0 線性推進到 1。
 * - 像素座標 x,y 永遠由格子座標與 progress 推算，確保角色
 *   沿格子中心線移動、不會出現位置偏移。
 * - 只有抵達格子（progress 歸零、站在格子邊界上）的瞬間才允許
 *   選擇新方向，因此無法在兩格之間任意轉彎或切牆角。
 * - 方向鍵「新按下」的瞬間會記入 buffered（轉向預輸入），
 *   抵達可轉彎的格子時自動套用；緩衝保留至被套用或被新按鍵
 *   覆蓋為止（因此「提前按、放開」的預輸入依然有效）。
 * - 同時按多鍵時以固定順序（上→下→左→右）判定，避免抖動。
 * - 放開所有按鍵後角色即停止（與原始行為一致），但停止只發生
 *   在格子中心，當前移動必定走完，不會停在格子中間。
 * ===================================================================== */

/* 判斷格子 (col,row) 是否為合法通道（在地圖範圍內且非牆） */
static int tile_walkable(const LevelData *level, int col, int row)
{
    if (col < 0 || col >= level->cols || row < 0 || row >= level->rows)
        return 0;
    return level->tiles[row][col] != TILE_WALL;
}

/* 取得方向 dir 的單位向量 */
static void dir_vector(PlayerDir dir, float *dx, float *dy)
{
    *dx = 0.0f;
    *dy = 0.0f;
    switch (dir) {
    case PLAYER_DIR_UP:    *dy = -1.0f; break;
    case PLAYER_DIR_DOWN:  *dy =  1.0f; break;
    case PLAYER_DIR_LEFT:  *dx = -1.0f; break;
    case PLAYER_DIR_RIGHT: *dx =  1.0f; break;
    default: break;
    }
}

/* 依目前格子與方向，算出目標格子；合法回傳 1，越界或撞牆回傳 0 */
static int dir_target_tile(const LevelData *level, const Player *p,
                           PlayerDir dir, int *tc, int *tr)
{
    float dx, dy;
    dir_vector(dir, &dx, &dy);
    if (dx == 0.0f && dy == 0.0f)
        return 0;
    *tc = p->col + (int)dx;
    *tr = p->row + (int)dy;
    return tile_walkable(level, *tc, *tr);
}

/* 依像素座標（左上角）重算格子座標並對齊（產生器／初始化用） */
static void snap_to_grid(Player *p)
{
    p->col = (int)(p->x / TILE_SIZE);
    p->row = (int)(p->y / TILE_SIZE);
    p->tgt_col = p->col;
    p->tgt_row = p->row;
    p->progress = 0.0f;
}

/* 由格子座標與 progress 推算像素座標（沿格子中心線） */
static void sync_position(Player *p)
{
    float fx = (float)p->col, fy = (float)p->row;
    float tx = (float)p->tgt_col, ty = (float)p->tgt_row;
    p->x = (fx + (tx - fx) * p->progress) * (float)TILE_SIZE;
    p->y = (fy + (ty - fy) * p->progress) * (float)TILE_SIZE;
}

/* 偵測「新按下」的方向鍵並更新轉向預輸入（buffered）。
 * 同一幀多鍵同時按下時，依固定順序（上→下→左→右）取一個，
 * 確保判定結果穩定、不會抖動。
 *
 * 緩衝生命週期：方向鍵「新按下」的瞬間記入 buffered；此後即使
 * 放開按鍵，緩衝仍保留，直到「抵達可轉彎的格子被套用」或「被
 * 新的方向按鍵覆蓋」為止。這樣「提前按、放開」的預輸入才有效。 */
static void update_input_buffer(Player *p, const InputState *in)
{
    PlayerDir pressed = PLAYER_DIR_NONE;

    if (in->up    && !p->prev_in.up)    pressed = PLAYER_DIR_UP;
    else if (in->down  && !p->prev_in.down)  pressed = PLAYER_DIR_DOWN;
    else if (in->left  && !p->prev_in.left)  pressed = PLAYER_DIR_LEFT;
    else if (in->right && !p->prev_in.right) pressed = PLAYER_DIR_RIGHT;

    if (pressed != PLAYER_DIR_NONE)
        p->buffered = pressed; /* 新按鍵覆蓋舊緩衝 */

    p->prev_in = *in;
}

/* 在格子 (p->col,p->row) 決定下一步方向。
 * 優先序：轉向預輸入 buffered → 目前按住的鍵（固定順序）。
 * 選到的方向若為 buffered，則消耗（清除）該緩衝。
 * 回傳 PLAYER_DIR_NONE 表示無輸入或四周皆不通、應停止。
 *
 * 注意：不設「繼續直行」候選——放開所有按鍵後角色即停止（與原始
 * 行為及經典 Pac-Man 一致）；但「停止」只發生在抵達格子中心時，
 * 當前移動必定走完，不會停在格子中間而破壞網格對齊。 */
static PlayerDir choose_direction(Player *p, const LevelData *level,
                                  const InputState *in)
{
    PlayerDir cands[5];
    int n = 0, i;
    int tc, tr;

    /* 1) 轉向預輸入（最高優先） */
    if (p->buffered != PLAYER_DIR_NONE)
        cands[n++] = p->buffered;

    /* 2) 目前按住的鍵：固定順序，避免多鍵同時按下時抖動 */
    if (in->up)    cands[n++] = PLAYER_DIR_UP;
    if (in->down)  cands[n++] = PLAYER_DIR_DOWN;
    if (in->left)  cands[n++] = PLAYER_DIR_LEFT;
    if (in->right) cands[n++] = PLAYER_DIR_RIGHT;

    for (i = 0; i < n; i++) {
        if (dir_target_tile(level, p, cands[i], &tc, &tr)) {
            if (cands[i] == p->buffered)
                p->buffered = PLAYER_DIR_NONE; /* 消耗預輸入 */
            return cands[i];
        }
    }
    return PLAYER_DIR_NONE;
}

/* 開始朝方向 dir 移動（只能在「站在格子上」時呼叫；
 * 目標格子必為合法通道，由 choose_direction 過濾後才呼叫） */
static void begin_move(Player *p, PlayerDir dir)
{
    float dx, dy;
    p->dir = dir;
    dir_vector(dir, &dx, &dy);
    p->tgt_col = p->col + (int)dx;
    p->tgt_row = p->row + (int)dy;
    p->progress = 0.0f;
}

void player_init(Player *p, float x, float y)
{
    p->x = x;
    p->y = y;
    p->dir = PLAYER_DIR_NONE;
    snap_to_grid(p);
    p->buffered = PLAYER_DIR_NONE;
    memset(&p->prev_in, 0, sizeof(p->prev_in));
    p->anim_timer = 0.0f;
    p->anim_frame = 0;
}

void player_spawn(Player *p, LevelData *level)
{
    int r, c;

    /* 預設起點（找不到 P 時使用） */
    player_init(p, (float)TILE_SIZE, (float)TILE_SIZE);

    for (r = 0; r < level->rows; r++) {
        for (c = 0; c < level->cols; c++) {
            if (level->tiles[r][c] == TILE_PLAYER_START) {
                player_init(p, (float)(c * TILE_SIZE), (float)(r * TILE_SIZE));
                level->tiles[r][c] = TILE_EMPTY; /* 起點標記轉為空地 */
            }
        }
    }
}

TileType player_update(Player *p, LevelData *level,
                       const InputState *in, ActiveEffect *effect, float dt)
{
    float speed, budget, dist;
    PlayerDir dir;
    TileType picked = TILE_EMPTY;
    int pc, pr;

    if (p == NULL || level == NULL || in == NULL || effect == NULL)
        return TILE_EMPTY;

    /* 速度 = 基礎速度 × 道具倍率 */
    speed = PLAYER_BASE_SPEED * item_speed_multiplier(effect);

    /* 更新輸入緩衝（偵測新按下的方向鍵） */
    update_input_buffer(p, in);

    /* --- 網格移動主迴圈 ---
     * budget 為本幀可移動的像素數；每抵達一個格子就重新選擇方向，
     * 直到 budget 用盡或無路可走。dt 已由 main.c 上限 0.05 秒，
     * 一般情況一幀最多跨一格，迴圈僅防卡頓幀。 */
    budget = speed * dt;
    while (budget > 0.0f) {
        if (p->dir == PLAYER_DIR_NONE) {
            /* 靜止中：嘗試起步（含預輸入與按住的鍵） */
            dir = choose_direction(p, level, in);
            if (dir == PLAYER_DIR_NONE)
                break; /* 四周皆不通，保持靜止 */
            begin_move(p, dir);
        }

        /* 往目標格子推進 */
        dist = (1.0f - p->progress) * (float)TILE_SIZE;
        if (budget < dist) {
            /* 幀內移動量不足以抵達目標格子：推進進度 */
            p->progress += budget / (float)TILE_SIZE;
            budget = 0.0f;
            sync_position(p);
        } else {
            /* 抵達目標格子：格子座標推進並吸附，再重新選擇方向 */
            budget -= dist;
            p->col = p->tgt_col;
            p->row = p->tgt_row;
            p->progress = 0.0f;
            sync_position(p);

            dir = choose_direction(p, level, in);
            if (dir == PLAYER_DIR_NONE) {
                p->dir = PLAYER_DIR_NONE; /* 死路：停在格子上 */
                break;
            }
            begin_move(p, dir);
        }
    }

    /* 動畫計時：移動時累加，每 0.15 秒切換一格（日後換成 sprite 幀） */
    if (p->dir != PLAYER_DIR_NONE) {
        p->anim_timer += dt;
        if (p->anim_timer >= 0.15f) {
            p->anim_timer -= 0.15f;
            p->anim_frame = (p->anim_frame + 1) % 2;
        }
    } else {
        p->anim_timer = 0.0f;
    }

    /* 偵測主角目前所在圖塊（以中心點為準） */
    pc = (int)((p->x + TILE_SIZE * 0.5f) / TILE_SIZE);
    pr = (int)((p->y + TILE_SIZE * 0.5f) / TILE_SIZE);
    if (pc >= 0 && pc < level->cols && pr >= 0 && pr < level->rows) {
        TileType t = level->tiles[pr][pc];
        if (t == TILE_KEY) {
            level->tiles[pr][pc] = TILE_EMPTY;
            picked = TILE_KEY; /* 場景切換由 game 層決定 */
        } else if (t == TILE_SPEED_UP) {
            item_apply(effect, EFFECT_SPEED_UP, SPEED_UP_DURATION);
            level->tiles[pr][pc] = TILE_EMPTY;
            picked = TILE_SPEED_UP;
        } else if (t == TILE_SPEED_DOWN) {
            item_apply(effect, EFFECT_SPEED_DOWN, SPEED_DOWN_DURATION);
            level->tiles[pr][pc] = TILE_EMPTY;
            picked = TILE_SPEED_DOWN;
        } else if (t == TILE_DESTINATION) {
            /* 目的地：不移除圖塊（未持鑰匙時走上去不觸發，
             * 持鑰匙後可重複踩上去；是否過關由 game 層以 key_collected 把關） */
            picked = TILE_DESTINATION;
        }
    }

    return picked;
}

void player_render(const Player *p, HDC hdc)
{
    /* 吃豆人造型（依移動方向張口）；PlayerDir 數值與 render_player 方向參數一致 */
    render_player(hdc, p->x, p->y, (float)TILE_SIZE, (int)p->dir);
}
