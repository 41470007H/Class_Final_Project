#ifndef PLAYER_H
#define PLAYER_H

#include <windows.h>
#include "core/level.h"
#include "core/item.h"
#include "core/input.h"

/* =====================================================================
 * 主角系統（player-system）
 * - 擁有主角的座標、方向、移動、碰撞與（日後）動畫狀態。
 * - 拾取 +／- 道具時呼叫 item_apply()；
 *   移動速度使用 PLAYER_BASE_SPEED * item_speed_multiplier(&effect)。
 * ===================================================================== */

/* 主角方向（與 game.c 佔位版一致） */
typedef enum {
    PLAYER_DIR_NONE = -1,   /* 靜止 */
    PLAYER_DIR_UP = 0,
    PLAYER_DIR_DOWN,
    PLAYER_DIR_LEFT,
    PLAYER_DIR_RIGHT
} PlayerDir;

typedef struct {
    float x;                /* 像素座標（左上角） */
    float y;
    PlayerDir dir;          /* 目前移動方向 */
    float anim_timer;       /* 動畫計時器（秒），移動時累加 */
    int anim_frame;         /* 目前動畫幀（0 起算，供日後 sprite 使用） */
} Player;

/* 初始化主角於指定像素座標（左上角），方向設為靜止 */
void player_init(Player *p, float x, float y);

/* 在關卡中尋找 P（TILE_PLAYER_START）起點並初始化主角；
 * 找到後會把該圖塊轉為空地。找不到則使用 (TILE_SIZE, TILE_SIZE) 預設位置。 */
void player_spawn(Player *p, LevelData *level);

/* 每幀更新：讀取輸入、計算速度（含道具倍率）、四向移動、
 * 軸向分離碰撞（先 X 後 Y，可沿牆滑行）、拾取圖塊與動畫計時。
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
