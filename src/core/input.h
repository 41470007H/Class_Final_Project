#ifndef INPUT_H
#define INPUT_H

/* 輸入狀態 — 每幀呼叫 input_update() 讀取按鍵狀態。
 * 支援方向鍵與 WASD。 */

typedef struct {
    int up;
    int down;
    int left;
    int right;
} InputState;

void input_update(void);

/* 取得目前輸入狀態（唯讀） */
const InputState *input_get(void);

#endif /* INPUT_H */
