#ifndef GAME_H
#define GAME_H

#include <windows.h>
#include "level.h"
#include "item.h"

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
    /* --- 佔位用的主角狀態（player-system 團隊接手後可移入 src/player/） --- */
    float player_x;                  /* 像素座標（左上角） */
    float player_y;
    float player_dir;                /* 目前移動方向：0 上 1 下 2 左 3 右，-1 靜止 */
    /* --- 佔位用的怪獸狀態（enemy-system 團隊接手後可移入 src/enemy/） --- */
    float enemy_x;                   /* 像素座標（左上角） */
    float enemy_y;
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
