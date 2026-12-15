#include <windows.h>
#include "core/game.h"
#include "core/render.h"
#include "core/input.h"
#include "core/config.h"

/* =====================================================================
 * 程式進入點：註冊視窗、建立 GameState、執行主迴圈。
 * 使用 GetTickCount 計算 dt（秒），驅動 game_update / game_render。
 * ===================================================================== */

static const wchar_t *CLASS_NAME = L"PacmanMazeWindowClass";
static GameState g_game;

/* 視窗程序：處理訊息並轉發按鍵給 game_handle_key */
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_KEYDOWN:
        /* ESC 直接結束程式 */
        if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
            return 0;
        }
        game_handle_key(&g_game, (int)wParam);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                      LPWSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEXW wc;
    HWND hwnd;
    MSG msg;
    HDC back_dc = NULL;
    HBITMAP back_bmp = NULL;
    HDC mem_dc = NULL;
    DWORD last_tick, now_tick;
    float dt;

    (void)hPrevInstance;
    (void)lpCmdLine;

    /* --- 註冊視窗類別 --- */
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&wc))
        return 1;

    /* --- 建立視窗（固定大小、不可調整） --- */
    hwnd = CreateWindowExW(
        0, CLASS_NAME, L"PACMAN Maze",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, WINDOW_WIDTH, WINDOW_HEIGHT,
        NULL, NULL, hInstance, NULL);
    if (hwnd == NULL)
        return 1;

    /* 依客戶區大小調整視窗，確保迷宮完整可見 */
    {
        RECT rc = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
        AdjustWindowRect(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
        SetWindowPos(hwnd, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
                     SWP_NOMOVE | SWP_NOZORDER);
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    /* --- 初始化遊戲 --- */
    game_init(&g_game);

    /* --- 主迴圈 --- */
    last_tick = GetTickCount();
    for (;;) {
        /* 處理所有待處理訊息 */
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT)
                goto cleanup;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        /* 計算 dt（秒），上限 0.05 秒避免卡頓後大跳幀 */
        now_tick = GetTickCount();
        dt = (float)(now_tick - last_tick) / 1000.0f;
        if (dt > 0.05f)
            dt = 0.05f;
        last_tick = now_tick;

        /* 更新邏輯與繪製 */
        input_update();
        game_update(&g_game, dt);

        if (render_begin(hwnd, &back_dc, &back_bmp, &mem_dc)) {
            game_render(&g_game, back_dc);
            render_end(hwnd, back_dc, back_bmp, mem_dc);
        }

        Sleep(10); /* 約 100 FPS 上限，降低 CPU 占用 */
    }

cleanup:
    return (int)msg.wParam;
}