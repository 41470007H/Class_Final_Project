#ifndef UI_H
#define UI_H

#include <windows.h>
#include "core/game.h"

/* =====================================================================
 * UI 繪製模組（擁有目錄：src/ui/，分支：feat/ui-system）
 *
 * 負責 HUD（關卡、生命、道具倒數）與主選單、過關／失敗／勝利畫面。
 * game.c 的 game_render() 依場景呼叫下列函式；迷宮與主角仍由 core 的
 * render_maze() / render_block() 繪製，UI 只負責文字與覆蓋層。
 * ===================================================================== */

/* 底部 HUD：關卡、生命、道具倒數（於 PLAYING 場景呼叫） */
void ui_draw_hud(HDC hdc, const GameState *game);

/* 主選單（於 MENU 場景呼叫） */
void ui_draw_menu(HDC hdc);

/* 過關畫面（於 LEVEL_CLEAR 場景呼叫，迷宮已由 core 繪製） */
void ui_draw_level_clear(HDC hdc);

/* 失敗畫面（於 GAME_OVER 場景呼叫） */
void ui_draw_game_over(HDC hdc);

/* 勝利畫面（於 VICTORY 場景呼叫） */
void ui_draw_victory(HDC hdc);

#endif /* UI_H */