#ifndef ITEM_H
#define ITEM_H

/* 增減益道具效果 — 介面契約
 * player-system 拾取道具時呼叫 item_apply()，
 * 計算移動速度時使用 item_speed_multiplier()。 */

typedef enum {
    EFFECT_NONE = 0,
    EFFECT_SPEED_UP,   /* 加速 */
    EFFECT_SPEED_DOWN  /* 減速 */
} EffectType;

typedef struct {
    EffectType type;
    float remaining;   /* 剩餘秒數 */
    float duration;    /* 總秒數（給 HUD 顯示用） */
} ActiveEffect;

/* 清除目前效果 */
void item_reset(ActiveEffect *effect);

/* 套用效果（同類型會刷新時間；新效果會覆蓋舊效果） */
void item_apply(ActiveEffect *effect, EffectType type, float duration);

/* 每幀更新倒數，效果結束時自動清除 */
void item_update(ActiveEffect *effect, float dt);

/* 取得目前速度倍率：1.0 正常、>1 加速、<1 減速 */
float item_speed_multiplier(const ActiveEffect *effect);

#endif /* ITEM_H */
