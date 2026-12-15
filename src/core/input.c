#include "input.h"
#include <windows.h>

static InputState g_input;

static int is_key_down(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

void input_update(void)
{
    g_input.up    = is_key_down(VK_UP)    || is_key_down('W');
    g_input.down  = is_key_down(VK_DOWN)  || is_key_down('S');
    g_input.left  = is_key_down(VK_LEFT)  || is_key_down('A');
    g_input.right = is_key_down(VK_RIGHT) || is_key_down('D');
}

const InputState *input_get(void)
{
    return &g_input;
}
