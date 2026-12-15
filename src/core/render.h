#ifndef RENDER_H
#define RENDER_H

#include <windows.h>
#include "level.h"

/* 繪圖輔助 — GDI 雙緩衝與圖塊繪製。
 * ui-system 團隊可在此擴充 HUD 與選單繪製。 */

/* 建立與視窗客戶區同大小的雙緩衝 HDC 與點陣圖。
 * 成功回傳 1，失敗回傳 0。 */
int render_begin(HWND hwnd, HDC *back_dc, HBITMAP *back_bmp, HDC *mem_dc);

/* 結束本幀：把緩衝區內容貼到視窗後釋放 DC（不釋放點陣圖） */
void render_end(HWND hwnd, HDC back_dc, HBITMAP back_bmp, HDC mem_dc);

/* 繪製單一格圖塊（x, y 為像素座標） */
void render_tile(HDC hdc, TileType tile, int px, int py);

/* 繪製整個迷宮 */
void render_maze(HDC hdc, const LevelData *level);

/* 繪製一個實心方塊（主角／怪獸的佔位繪圖） */
void render_block(HDC hdc, float x, float y, float size, COLORREF color);

#endif /* RENDER_H */
