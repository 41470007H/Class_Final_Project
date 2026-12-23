#ifndef PLAYER_H
#define PLAYER_H

#include <windows.h>
#include "core/level.h"
#include "core/item.h"
#include "core/input.h"

/* =====================================================================
 * 主角系統（player-system）
 * - 擁有主角的座標、方向、移動、碰撞與（日後）動畫狀態。
 * - 移動機制：Pac-Man 式四方向網格移動。
 *   角色只能在格子間沿直線移動，抵達格子後才允許轉彎，
 *   禁止斜向移動與穿越牆壁。
 * - 拾取 +／- 道具時呼叫 item_apply()；
 *   移動速度使用 PLAYER_BASE_SPEED * item_speed_multiplier(&effect)。
 * ===================================================================== */

/* 主角方向（僅四向＋靜止，與 game.c 佔位版一致） */
typedef enum {
    PLAYER_DIR_NONE = -1,   /* 靜止 */
    PLAYER_DIR_UP = 0,
    PLAYER_DIR_DOWN,
    PLAYER_DIR_LEFT,
    PLAYER_DIR_RIGHT
} PlayerDir;

typedef struct {
    float x;                /* 像素座標（左上角），沿格子中心線移動 */
    float y;
    PlayerDir dir;          /* 目前移動方向（PLAYER_DIR_NONE 為靜止） */

    /* --- 網格移動狀態 --- */
    int col, row;           /* 目前所在（或離開）的格子座標 */
    int tgt_col, tgt_row;   /* 移動目標格子（dir 為 NONE 時與 col/row 相同） */
    float progress;         /* 前往目標格子的進度（0.0～1.0） */
    PlayerDir buffered;     /* 轉向預輸入（在可轉彎的格子自動套用） */
    InputState prev_in;     /* 上一幀輸入狀態（偵測「新按下」的方向鍵） */

    float anim_timer;       /* 動畫計時器（秒），移動時累加 */
    int anim_frame;         /* 目前動畫幀（0 起算，供日後 sprite 使用） */
} Player;

/* 初始化主角於指定像素座標（左上角），方向設為靜止 */
void player_init(Player *p, float x, float y);

/* 在關卡中尋找 P（TILE_PLAYER_START）起點並初始化主角；
 * 找到後會把該圖塊轉為空地。找不到則使用 (TILE_SIZE, TILE_SIZE) 預設位置。 */
void player_spawn(Player *p, LevelData *level);

/* 每幀更新：讀取輸入（含轉向預輸入緩衝）、以網格四方向移動、
 * 牆壁阻擋判定、拾取圖塊與動畫計時。
 * 規則：
 * - 只能上／下／左／右移動，禁止斜向。
 * - 只能在格子處轉彎（抵達格子邊界才接受新方向）。
 * - 按住方向鍵可連續移動；提前按下的方向會暫存（Input Buffer），
 *   抵達可轉彎的格子時自動套用。
 * - 同時按多鍵時以固定順序（上→下→左→右）判定，避免抖動。
 *
 * 回傳本幀拾取到的圖塊類型（TILE_EMPTY 表示未拾取）：
 * - TILE_KEY        ：已清除該圖塊，由 game 層標記 key_collected。
 * - TILE_SPEED_UP / TILE_SPEED_DOWN：已呼叫 item_apply() 套用效果並清除圖塊。
 * - TILE_DESTINATION：踩在目的地上（圖塊保留，不清除）；
 *   是否過關由 game 層以 key_collected 決定。
 *
 * effect 不可為 NULL（內部會使用 item_apply / item_speed_multiplier）。 */
TileType player_update(Player *p, LevelData *level,
                       const InputState *in, ActiveEffect *effect, float dt);

/* 繪製主角（吃豆人造型，依移動方向張口） */
void player_render(const Player *p, HDC hdc);

#endif /* PLAYER_H */
