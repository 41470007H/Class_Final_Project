#include "render.h"
#include "config.h"

/* =====================================================================
 * GDI 雙緩衝繪圖
 * 緩衝點陣圖以 static 保存、跨幀重用（尺寸變動時才重建），
 * 因此 render_end 只釋放 DC、不釋放點陣圖（符合 render.h 契約）。
 * ===================================================================== */

static HDC    s_back_dc  = NULL;   /* 緩衝區 DC */
static HBITMAP s_back_bmp = NULL;  /* 緩衝區點陣圖 */
static HDC    s_mem_dc   = NULL;   /* 選取點陣圖用的記憶體 DC */
static int    s_width    = 0;      /* 目前緩衝區寬（像素） */
static int    s_height   = 0;      /* 目前緩衝區高（像素） */

int render_begin(HWND hwnd, HDC *back_dc, HBITMAP *back_bmp, HDC *mem_dc)
{
    RECT rc;
    int w, h;

    if (hwnd == NULL || back_dc == NULL || back_bmp == NULL || mem_dc == NULL)
        return 0;

    GetClientRect(hwnd, &rc);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0)
        return 0;

    /* 尺寸變動或首次呼叫：重建緩衝區 */
    if (s_back_bmp == NULL || w != s_width || h != s_height) {
        HDC window_dc = GetDC(hwnd);
        if (window_dc == NULL)
            return 0;

        if (s_back_bmp != NULL) {
            DeleteObject(s_back_bmp);
            s_back_bmp = NULL;
        }
        if (s_mem_dc != NULL) {
            ReleaseDC(hwnd, s_mem_dc);
            s_mem_dc = NULL;
        }
        if (s_back_dc != NULL) {
            ReleaseDC(hwnd, s_back_dc);
            s_back_dc = NULL;
        }

        s_mem_dc = CreateCompatibleDC(window_dc);
        if (s_mem_dc == NULL) { ReleaseDC(hwnd, window_dc); return 0; }

        s_back_bmp = CreateCompatibleBitmap(window_dc, w, h);
        if (s_back_bmp == NULL) {
            ReleaseDC(hwnd, s_mem_dc);
            ReleaseDC(hwnd, window_dc);
            s_mem_dc = NULL;
            return 0;
        }

        s_back_dc = CreateCompatibleDC(window_dc);
        ReleaseDC(hwnd, window_dc);
        if (s_back_dc == NULL) {
            DeleteObject(s_back_bmp);
            ReleaseDC(hwnd, s_mem_dc);
            s_back_bmp = NULL;
            s_mem_dc = NULL;
            return 0;
        }

        SelectObject(s_back_dc, s_back_bmp);
        s_width = w;
        s_height = h;
    }

    *back_dc = s_back_dc;
    *back_bmp = s_back_bmp;
    *mem_dc = s_mem_dc;
    return 1;
}

void render_end(HWND hwnd, HDC back_dc, HBITMAP back_bmp, HDC mem_dc)
{
    HDC window_dc;

    (void)back_bmp; /* 點陣圖跨幀重用，不在此釋放 */
    (void)mem_dc;

    if (hwnd == NULL || back_dc == NULL)
        return;

    window_dc = GetDC(hwnd);
    if (window_dc != NULL) {
        BitBlt(window_dc, 0, 0, s_width, s_height, back_dc, 0, 0, SRCCOPY);
        ReleaseDC(hwnd, window_dc);
    }
}

void render_tile(HDC hdc, TileType tile, int px, int py)
{
    COLORREF color;
    HBRUSH brush;
    RECT rect;

    switch (tile) {
    case TILE_WALL:        color = RGB(40, 40, 120);  break;  /* 深藍牆 */
    case TILE_EMPTY:       color = RGB(0, 0, 0);      break;  /* 黑色空地 */
    case TILE_KEY:         color = RGB(255, 215, 0);  break;  /* 金色鑰匙 */
    case TILE_SPEED_UP:    color = RGB(0, 200, 255);  break;  /* 青色加速 */
    case TILE_SPEED_DOWN:  color = RGB(255, 80, 0);   break;  /* 橙色減速 */
    case TILE_PLAYER_START:
    case TILE_ENEMY_START:
    default:               color = RGB(0, 0, 0);      break;  /* 起點視為空地 */
    }

    brush = CreateSolidBrush(color);
    if (brush == NULL)
        return;

    rect.left = px;
    rect.top = py;
    rect.right = px + TILE_SIZE;
    rect.bottom = py + TILE_SIZE;
    FillRect(hdc, &rect, brush);
    DeleteObject(brush);

    /* 牆壁加邊框增加立體感 */
    if (tile == TILE_WALL) {
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(80, 80, 200));
        HPEN old_pen = (HPEN)SelectObject(hdc, pen);
        HBRUSH old_brush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, px, py, px + TILE_SIZE, py + TILE_SIZE);
        SelectObject(hdc, old_brush);
        SelectObject(hdc, old_pen);
        DeleteObject(pen);
    }
}

void render_maze(HDC hdc, const LevelData *level)
{
    int r, c;

    if (hdc == NULL || level == NULL)
        return;

    for (r = 0; r < level->rows; r++) {
        for (c = 0; c < level->cols; c++) {
            render_tile(hdc, level->tiles[r][c], c * TILE_SIZE, r * TILE_SIZE);
        }
    }
}

void render_block(HDC hdc, float x, float y, float size, COLORREF color)
{
    HBRUSH brush;
    RECT rect;

    if (hdc == NULL)
        return;

    brush = CreateSolidBrush(color);
    if (brush == NULL)
        return;

    rect.left = (LONG)x;
    rect.top = (LONG)y;
    rect.right = (LONG)(x + size);
    rect.bottom = (LONG)(y + size);
    FillRect(hdc, &rect, brush);
    DeleteObject(brush);
}