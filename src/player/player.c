#include "player.h"
#include "core/config.h"
#include "core/render.h"

/* 主角碰撞盒每邊縮進像素：碰撞盒略小於圖塊，預留通道容錯，
 * 避免通過 1 格寬出入口／窄通道時因微小偏移卡牆（代價：貼牆時視覺輕微重疊）。
 * （原為 game.c 的 doorway-stuck 修正，主角邏輯移入本檔後隨之移植。） */
#define PLAYER_HITBOX_INSET 4.0f

/* =====================================================================
 * 主角邏輯：移動、碰撞、拾取與動畫計時。
 * 自 src/core/game.c 的佔位方塊邏輯接手而來。
 * ===================================================================== */

/* 判斷以像素座標 (x,y)、邊長 size 的矩形是否撞上牆壁或越界 */
static int rect_hits_wall(const LevelData *level, float x, float y, float size)
{
    int c0 = (int)(x / TILE_SIZE);
    int r0 = (int)(y / TILE_SIZE);
    int c1 = (int)((x + size - 1) / TILE_SIZE);
    int r1 = (int)((y + size - 1) / TILE_SIZE);
    int r, c;

    for (r = r0; r <= r1; r++) {
        for (c = c0; c <= c1; c++) {
            if (r < 0 || r >= level->rows || c < 0 || c >= level->cols)
                return 1;
            if (level->tiles[r][c] == TILE_WALL)
                return 1;
        }
    }
    return 0;
}

void player_init(Player *p, float x, float y)
{
    p->x = x;
    p->y = y;
    p->dir = PLAYER_DIR_NONE;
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
    float speed, dx = 0.0f, dy = 0.0f, nx, ny;
    int pc, pr;
    TileType picked = TILE_EMPTY;

    if (p == NULL || level == NULL || in == NULL || effect == NULL)
        return TILE_EMPTY;

    if (in->up)    dy -= 1.0f;
    if (in->down)  dy += 1.0f;
    if (in->left)  dx -= 1.0f;
    if (in->right) dx += 1.0f;

    /* 速度 = 基礎速度 × 道具倍率 */
    speed = PLAYER_BASE_SPEED * item_speed_multiplier(effect);

    /* 更新方向標記（供繪圖與日後怪獸 AI 參考） */
    if (dx > 0)      p->dir = PLAYER_DIR_RIGHT;
    else if (dx < 0) p->dir = PLAYER_DIR_LEFT;
    else if (dy > 0) p->dir = PLAYER_DIR_DOWN;
    else if (dy < 0) p->dir = PLAYER_DIR_UP;

    /* 軸向分離碰撞：先 X 後 Y，可沿牆滑行。
     * 碰撞盒使用「縮進後」的矩形（每邊內縮 PLAYER_HITBOX_INSET），
     * 讓主角在 1 格寬通道／出入口保有容錯，不會因微小偏移卡牆。 */
    {
        float hit_size = (float)TILE_SIZE - 2.0f * PLAYER_HITBOX_INSET;
        nx = p->x + dx * speed * dt;
        ny = p->y + dy * speed * dt;
        if (!rect_hits_wall(level,
                            nx + PLAYER_HITBOX_INSET,
                            p->y + PLAYER_HITBOX_INSET, hit_size))
            p->x = nx;
        if (!rect_hits_wall(level,
                            p->x + PLAYER_HITBOX_INSET,
                            ny + PLAYER_HITBOX_INSET, hit_size))
            p->y = ny;
    }

    /* 動畫計時：移動時累加，每 0.15 秒切換一格（日後換成 sprite 幀） */
    if (dx != 0.0f || dy != 0.0f) {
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
