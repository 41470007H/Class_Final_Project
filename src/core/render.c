#include "render.h"
#include "config.h"
#include <math.h>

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

/* 在圖塊內以相對座標 (0.0~1.0) 填入矩形 */
static void fill_tile_rect(HDC hdc, HBRUSH brush, int px, int py,
                           float x0, float y0, float x1, float y1)
{
    RECT r;
    r.left   = px + (int)(x0 * TILE_SIZE);
    r.top    = py + (int)(y0 * TILE_SIZE);
    r.right  = px + (int)(x1 * TILE_SIZE);
    r.bottom = py + (int)(y1 * TILE_SIZE);
    FillRect(hdc, &r, brush);
}

void render_tile(HDC hdc, TileType tile, int px, int py)
{
    HBRUSH brush;
    RECT rect;

    if (hdc == NULL)
        return;

    switch (tile) {
    case TILE_WALL: {
        /* 深藍磚牆：底色 + 磚縫 + 外框 */
        brush = CreateSolidBrush(RGB(40, 40, 120));
        if (brush == NULL) return;
        rect.left = px; rect.top = py;
        rect.right = px + TILE_SIZE; rect.bottom = py + TILE_SIZE;
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);

        {
            HPEN pen = CreatePen(PS_SOLID, 1, RGB(90, 90, 210));
            HPEN old_pen = (HPEN)SelectObject(hdc, pen);
            HBRUSH old_brush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            int mid = py + TILE_SIZE / 2;
            /* 外框 */
            Rectangle(hdc, px, py, px + TILE_SIZE, py + TILE_SIZE);
            /* 中間水平磚縫 */
            MoveToEx(hdc, px, mid, NULL);
            LineTo(hdc, px + TILE_SIZE, mid);
            /* 上半兩條豎縫、下半錯開三條（磚塊交錯） */
            MoveToEx(hdc, px + TILE_SIZE / 3, py, NULL);
            LineTo(hdc, px + TILE_SIZE / 3, mid);
            MoveToEx(hdc, px + 2 * TILE_SIZE / 3, py, NULL);
            LineTo(hdc, px + 2 * TILE_SIZE / 3, mid);
            MoveToEx(hdc, px + TILE_SIZE / 6, mid, NULL);
            LineTo(hdc, px + TILE_SIZE / 6, py + TILE_SIZE);
            MoveToEx(hdc, px + TILE_SIZE / 2, mid, NULL);
            LineTo(hdc, px + TILE_SIZE / 2, py + TILE_SIZE);
            MoveToEx(hdc, px + 5 * TILE_SIZE / 6, mid, NULL);
            LineTo(hdc, px + 5 * TILE_SIZE / 6, py + TILE_SIZE);
            SelectObject(hdc, old_brush);
            SelectObject(hdc, old_pen);
            DeleteObject(pen);
        }
        return;
    }

    case TILE_KEY: {
        /* 黑底 + 金色鑰匙圖示（ring 鑰匙圈、柄、兩齒）+ 金框 */
        brush = CreateSolidBrush(RGB(255, 215, 0));
        if (brush == NULL) return;
        rect.left = px; rect.top = py;
        rect.right = px + TILE_SIZE; rect.bottom = py + TILE_SIZE;
        FillRect(hdc, &rect, brush);   /* 框色 */
        DeleteObject(brush);

        brush = CreateSolidBrush(RGB(0, 0, 0));
        if (brush == NULL) return;
        fill_tile_rect(hdc, brush, px, py, 0.06f, 0.06f, 0.94f, 0.94f); /* 黑底 */
        DeleteObject(brush);

        brush = CreateSolidBrush(RGB(255, 215, 0));
        if (brush == NULL) return;
        /* 鑰匙圈（外環） */
        {
            RECT ring = { px + (int)(0.30f * TILE_SIZE), py + (int)(0.10f * TILE_SIZE),
                          px + (int)(0.70f * TILE_SIZE), py + (int)(0.46f * TILE_SIZE) };
            HBRUSH old = (HBRUSH)SelectObject(hdc, brush);
            Ellipse(hdc, ring.left, ring.top, ring.right, ring.bottom);
            SelectObject(hdc, old);
        }
        /* 圈內挖空 */
        {
            HBRUSH hole = CreateSolidBrush(RGB(0, 0, 0));
            RECT inner = { px + (int)(0.40f * TILE_SIZE), py + (int)(0.18f * TILE_SIZE),
                           px + (int)(0.60f * TILE_SIZE), py + (int)(0.38f * TILE_SIZE) };
            if (hole) {
                HBRUSH old = (HBRUSH)SelectObject(hdc, hole);
                Ellipse(hdc, inner.left, inner.top, inner.right, inner.bottom);
                SelectObject(hdc, old);
                DeleteObject(hole);
            }
        }
        /* 鑰匙柄 */
        fill_tile_rect(hdc, brush, px, py, 0.45f, 0.42f, 0.55f, 0.88f);
        /* 兩個齒（右側） */
        fill_tile_rect(hdc, brush, px, py, 0.55f, 0.60f, 0.72f, 0.70f);
        fill_tile_rect(hdc, brush, px, py, 0.55f, 0.76f, 0.66f, 0.86f);
        DeleteObject(brush);
        return;
    }

    case TILE_SPEED_UP: {
        /* 黑底 + 青色閃電 + 青框 */
        brush = CreateSolidBrush(RGB(0, 200, 255));
        if (brush == NULL) return;
        rect.left = px; rect.top = py;
        rect.right = px + TILE_SIZE; rect.bottom = py + TILE_SIZE;
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);

        brush = CreateSolidBrush(RGB(0, 0, 0));
        if (brush == NULL) return;
        fill_tile_rect(hdc, brush, px, py, 0.06f, 0.06f, 0.94f, 0.94f);
        DeleteObject(brush);

        {
            POINT bolt[7] = {
                { px + (int)(0.62f * TILE_SIZE), py + (int)(0.08f * TILE_SIZE) },
                { px + (int)(0.28f * TILE_SIZE), py + (int)(0.55f * TILE_SIZE) },
                { px + (int)(0.46f * TILE_SIZE), py + (int)(0.55f * TILE_SIZE) },
                { px + (int)(0.36f * TILE_SIZE), py + (int)(0.92f * TILE_SIZE) },
                { px + (int)(0.74f * TILE_SIZE), py + (int)(0.42f * TILE_SIZE) },
                { px + (int)(0.54f * TILE_SIZE), py + (int)(0.42f * TILE_SIZE) },
                { px + (int)(0.70f * TILE_SIZE), py + (int)(0.08f * TILE_SIZE) }
            };
            brush = CreateSolidBrush(RGB(0, 200, 255));
            if (brush == NULL) return;
            {
                HBRUSH old = (HBRUSH)SelectObject(hdc, brush);
                Polygon(hdc, bolt, 7);
                SelectObject(hdc, old);
                DeleteObject(brush);
            }
        }
        return;
    }

    case TILE_SPEED_DOWN: {
        /* 黑底 + 橙色向下箭頭 + 橘框 */
        brush = CreateSolidBrush(RGB(255, 80, 0));
        if (brush == NULL) return;
        rect.left = px; rect.top = py;
        rect.right = px + TILE_SIZE; rect.bottom = py + TILE_SIZE;
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);

        brush = CreateSolidBrush(RGB(0, 0, 0));
        if (brush == NULL) return;
        fill_tile_rect(hdc, brush, px, py, 0.06f, 0.06f, 0.94f, 0.94f);
        DeleteObject(brush);

        brush = CreateSolidBrush(RGB(255, 80, 0));
        if (brush == NULL) return;
        /* 箭頭柄 */
        fill_tile_rect(hdc, brush, px, py, 0.42f, 0.10f, 0.58f, 0.55f);
        /* 箭頭三角 */
        {
            POINT head[3] = {
                { px + (int)(0.24f * TILE_SIZE), py + (int)(0.50f * TILE_SIZE) },
                { px + (int)(0.76f * TILE_SIZE), py + (int)(0.50f * TILE_SIZE) },
                { px + (int)(0.50f * TILE_SIZE), py + (int)(0.90f * TILE_SIZE) }
            };
            HBRUSH old = (HBRUSH)SelectObject(hdc, brush);
            Polygon(hdc, head, 3);
            SelectObject(hdc, old);
        }
        DeleteObject(brush);
        return;
    }

    case TILE_DESTINATION: {
        /* 黑底 + 綠色出口門 + 綠框（兩段式過關目標） */
        brush = CreateSolidBrush(RGB(0, 255, 120));
        if (brush == NULL) return;
        rect.left = px; rect.top = py;
        rect.right = px + TILE_SIZE; rect.bottom = py + TILE_SIZE;
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);

        brush = CreateSolidBrush(RGB(0, 0, 0));
        if (brush == NULL) return;
        fill_tile_rect(hdc, brush, px, py, 0.06f, 0.06f, 0.94f, 0.94f);
        DeleteObject(brush);

        brush = CreateSolidBrush(RGB(0, 255, 120));
        if (brush == NULL) return;
        /* 門框：左、右、上三邊 */
        fill_tile_rect(hdc, brush, px, py, 0.22f, 0.12f, 0.32f, 0.88f);
        fill_tile_rect(hdc, brush, px, py, 0.68f, 0.12f, 0.78f, 0.88f);
        fill_tile_rect(hdc, brush, px, py, 0.22f, 0.12f, 0.78f, 0.22f);
        /* 門把 */
        fill_tile_rect(hdc, brush, px, py, 0.58f, 0.48f, 0.66f, 0.56f);
        DeleteObject(brush);
        return;
    }

    case TILE_PLAYER_START:
    case TILE_ENEMY_START:
    case TILE_EMPTY:
    default: {
        /* 空地：黑色（起點載入後會轉為空地） */
        brush = CreateSolidBrush(RGB(0, 0, 0));
        if (brush == NULL) return;
        rect.left = px; rect.top = py;
        rect.right = px + TILE_SIZE; rect.bottom = py + TILE_SIZE;
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);
        return;
    }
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

void render_player(HDC hdc, float x, float y, float size, int dir)
{
    int left, top, right, bottom;
    int cx, cy, mouth_start, ex, ey;
    int rx, ry, x1, y1, x2, y2;
    float ang1, ang2;
    HBRUSH body, mouth, eye;
    HPEN pen, old_pen;
    HBRUSH old_brush;

    if (hdc == NULL || size <= 0.0f)
        return;

    left = (int)x;
    top = (int)y;
    right = left + (int)size;
    bottom = top + (int)size;
    cx = (left + right) / 2;
    cy = (top + bottom) / 2;

    /* 方向 → 嘴巴角度（GDI：0° 指向右、順時針為正） */
    switch (dir) {
    case 0:  mouth_start = 235; break;  /* 上 */
    case 1:  mouth_start = 55;  break;  /* 下 */
    case 2:  mouth_start = 145; break;  /* 左 */
    case 3:  mouth_start = -35; break;  /* 右 */
    default: mouth_start = -35; break;  /* 靜止：朝右 */
    }

    body = CreateSolidBrush(RGB(255, 220, 0));
    mouth = CreateSolidBrush(RGB(0, 0, 0));
    eye = CreateSolidBrush(RGB(0, 0, 0));
    pen = CreatePen(PS_SOLID, 1, RGB(200, 170, 0));
    if (body == NULL || mouth == NULL || eye == NULL || pen == NULL) {
        if (body) DeleteObject(body);
        if (mouth) DeleteObject(mouth);
        if (eye) DeleteObject(eye);
        if (pen) DeleteObject(pen);
        return;
    }

    /* 身體：黃色圓形 + 深黃描邊 */
    old_pen = (HPEN)SelectObject(hdc, pen);
    old_brush = (HBRUSH)SelectObject(hdc, body);
    Ellipse(hdc, left, top, right, bottom);
    SelectObject(hdc, old_brush);
    SelectObject(hdc, old_pen);

    /* 嘴巴：黑色楔形（Pie 以背景色填滿扇形）
     * 扇形角度：mouth_start → mouth_start+70（GDI：0° 朝右、順時針為正）
     * 端點座標 = 圓心 + 半徑 × (cos, sin) */
    old_brush = (HBRUSH)SelectObject(hdc, mouth);
    rx = (right - left) / 2;
    ry = (bottom - top) / 2;
    ang1 = (float)mouth_start * 3.14159265f / 180.0f;
    ang2 = (float)(mouth_start + 70) * 3.14159265f / 180.0f;
    x1 = cx + (int)(rx * cosf(ang1));
    y1 = cy + (int)(ry * sinf(ang1));
    x2 = cx + (int)(rx * cosf(ang2));
    y2 = cy + (int)(ry * sinf(ang2));
    Pie(hdc, left, top, right, bottom, x1, y1, x2, y2);
    SelectObject(hdc, old_brush);

    /* 眼睛：上半部、依方向左右鏡像 */
    ex = cx + ((dir == 2) ? -(int)(size * 0.18f) : (int)(size * 0.18f));
    ey = cy - (int)(size * 0.22f);
    old_brush = (HBRUSH)SelectObject(hdc, eye);
    {
        RECT er = { ex - 2, ey - 2, ex + 2, ey + 2 };
        Ellipse(hdc, er.left, er.top, er.right, er.bottom);
    }
    SelectObject(hdc, old_brush);

    DeleteObject(body);
    DeleteObject(mouth);
    DeleteObject(eye);
    DeleteObject(pen);
}

void render_enemy(HDC hdc, float x, float y, float size)
{
    int left, top, right, bottom;
    int w, h, i;
    HBRUSH body, bg, white, pupil;
    HBRUSH old;

    if (hdc == NULL || size <= 0.0f)
        return;

    left = (int)x;
    top = (int)y;
    right = left + (int)size;
    bottom = top + (int)size;
    w = right - left;
    h = bottom - top;

    body = CreateSolidBrush(RGB(235, 70, 70));
    bg = CreateSolidBrush(RGB(0, 0, 0));
    white = CreateSolidBrush(RGB(255, 255, 255));
    pupil = CreateSolidBrush(RGB(40, 40, 160));
    if (body == NULL || bg == NULL || white == NULL || pupil == NULL) {
        if (body) DeleteObject(body);
        if (bg) DeleteObject(bg);
        if (white) DeleteObject(white);
        if (pupil) DeleteObject(pupil);
        return;
    }

    /* 身體：下半矩形 + 上半圓頭（Ghost 輪廓） */
    old = (HBRUSH)SelectObject(hdc, body);
    {
        RECT torso = { left, top + h / 3, right, bottom };
        FillRect(hdc, &torso, body);
    }
    Ellipse(hdc, left, top, right, top + (int)(h * 0.75f));
    SelectObject(hdc, old);

    /* 裙擺波浪：底邊切三個黑色三角缺口，形成垂掛的尖角 */
    old = (HBRUSH)SelectObject(hdc, bg);
    for (i = 0; i < 3; i++) {
        POINT notch[3];
        int nx = left + (int)(w * (0.10f + 0.30f * i));
        notch[0].x = nx;
        notch[0].y = bottom;
        notch[1].x = nx + (int)(w * 0.20f);
        notch[1].y = bottom;
        notch[2].x = nx + (int)(w * 0.10f);
        notch[2].y = bottom - (int)(h * 0.28f);
        Polygon(hdc, notch, 3);
    }
    SelectObject(hdc, old);

    /* 眼睛：兩顆白眼 + 藍色瞳孔 */
    old = (HBRUSH)SelectObject(hdc, white);
    {
        RECT le = { left + (int)(w * 0.14f), top + (int)(h * 0.22f),
                    left + (int)(w * 0.44f), top + (int)(h * 0.52f) };
        RECT re = { left + (int)(w * 0.56f), top + (int)(h * 0.22f),
                    left + (int)(w * 0.86f), top + (int)(h * 0.52f) };
        Ellipse(hdc, le.left, le.top, le.right, le.bottom);
        Ellipse(hdc, re.left, re.top, re.right, re.bottom);
    }
    SelectObject(hdc, old);

    old = (HBRUSH)SelectObject(hdc, pupil);
    {
        RECT lp = { left + (int)(w * 0.24f), top + (int)(h * 0.30f),
                    left + (int)(w * 0.38f), top + (int)(h * 0.46f) };
        RECT rp = { left + (int)(w * 0.62f), top + (int)(h * 0.30f),
                    left + (int)(w * 0.76f), top + (int)(h * 0.46f) };
        Ellipse(hdc, lp.left, lp.top, lp.right, lp.bottom);
        Ellipse(hdc, rp.left, rp.top, rp.right, rp.bottom);
    }
    SelectObject(hdc, old);

    DeleteObject(body);
    DeleteObject(bg);
    DeleteObject(white);
    DeleteObject(pupil);
}