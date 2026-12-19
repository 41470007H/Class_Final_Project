#ifndef GAME_H
#define GAME_H

#include <windows.h>
#include "level.h"
#include "item.h"
#include "player/player.h"
#include "enemies/enemy.h"

/* 怪物生成保護機制（移植自 origin/fix/enemy-spawn-safety）：
 * - 關卡載入後不立即生成怪物，等待 3～5 秒的隨機延遲才生成第一批怪物。
 * - 生成時檢查與玩家目前位置的距離：設計生成點 'E' 若距離玩家
 *   不足 ENEMY_SAFE_SPAWN_DISTANCE，則隨機重選可行走圖塊，
 *   直到符合安全距離為止。
 * - 隨機重選超過 ENEMY_SPAWN_MAX_RETRIES 次時，退化為離玩家最遠的
 *   可行走圖塊，確保小型關卡也能正常生成（不會無限迴圈）。 */
#define ENEMY_SPAWN_DELAY_MIN_SECONDS 3.0f
#define ENEMY_SPAWN_DELAY_MAX_SECONDS 5.0f
#define ENEMY_SAFE_SPAWN_DISTANCE 6    /* 切比雪夫距離（tile 單位）；大於追擊視線範圍 5 */
#define ENEMY_SPAWN_MAX_RETRIES 100

/* 遊戲場景 */
typedef enum {
    SCENE_MENU = 0,      /* 主選單（按 Enter 開始） */
    SCENE_PLAYING,       /* 遊戲中 */
    SCENE_LEVEL_CLEAR,   /* 單關完成（按 Enter 進入下一關） */
    SCENE_GAME_OVER,     /* 失敗（按 Enter 回到選單） */
    SCENE_VICTORY        /* 五關全破（按 Enter 回到選單） */
} SceneType;

typedef struct {
    SceneType scene;
    int current_level;               /* 目前關卡索引（0 起算） */
    int lives;                       /* 剩餘生命 */
    LevelData level;                 /* 目前關卡資料 */
    ActiveEffect effect;             /* 目前道具效果 */
    Player player;                   /* 主角狀態（邏輯見 src/player/） */
    int key_collected;               /* 本關是否已拾取 K（1=已解鎖目的地） */
    Enemy enemy;                     /* 怪獸狀態（邏輯見 src/enemies/） */
    int enemy_start_x;               /* 設計生成點（'E' 圖塊）x 座標（tile 單位） */
    int enemy_start_y;               /* 設計生成點（'E' 圖塊）y 座標（tile 單位） */
    float spawn_timer;               /* 距離怪物生成的剩餘秒數倒數（依 dt 遞減） */
    int enemy_spawned;               /* 怪物是否已生成（1=已生成） */
} GameState;

/* 初始化遊戲狀態（呼叫於遊戲啟動時） */
void game_init(GameState *game);

/* 每幀更新：依 dt（秒）推進遊戲邏輯 */
void game_update(GameState *game, float dt);

/* 繪製目前場景到 hdc */
void game_render(GameState *game, HDC hdc);

/* 處理 WM_KEYDOWN：vk_code 為虛擬按鍵碼 */
void game_handle_key(GameState *game, int vk_code);

#endif /* GAME_H */
