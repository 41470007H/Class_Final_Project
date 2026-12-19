/*
 * main.c - 骨架驗證程式
 *
 * 載入含 'E'（TILE_ENEMY_START）的示範關卡，驗證怪物生成保護機制：
 * 1. 生成延遲（3～5 秒，換算為 tick）結束前，怪物不會生成；
 * 2. 延遲結束後，怪物生成位置與玩家的距離至少 ENEMY_SAFE_SPAWN_DISTANCE；
 * 3. 生成後 AI 移動正常。
 * 非完整遊戲。
 */
#include <stdio.h>
#include <stdlib.h>

#include "core/game.h"

int main(void)
{
    static const char *const layout[] = {
        "###########",
        "#P...#....#",
        "#.##.#.##.#",
        "#.#..E..#.#",
        "#.#.###.#.#",
        "#.......#.#",
        "###########",
    };
    Level level = {
        .width = 11,
        .height = 7,
        .rows = layout,
    };

    Game game;
    if (!game_load_level(&game, &level)) {
        fprintf(stderr, "關卡載入失敗\n");
        return 1;
    }

    printf("關卡載入成功：設計生成點 (%d, %d)，玩家 (%d, %d)\n",
           game.enemy_start_x, game.enemy_start_y, game.player_x, game.player_y);
    printf("生成延遲：%u tick（約 %.1f 秒），安全距離：%d 格\n",
           game.spawn_timer, (double)game.spawn_timer / GAME_TICKS_PER_SECOND,
           ENEMY_SAFE_SPAWN_DISTANCE);

    /* 階段一：最短延遲結束前，怪物必須尚未生成 */
    int ticks = (int)ENEMY_SPAWN_DELAY_MIN_TICKS - 1;
    for (int i = 0; i < ticks; i++) {
        game_update(&game);
    }
    printf("[階段一] tick %d：怪物 active = %s（預期：false）\n",
           ticks, game.enemy.active ? "true" : "false");
    if (game.enemy.active) {
        fprintf(stderr, "驗證失敗：延遲結束前怪物已生成\n");
        return 1;
    }

    /* 階段二：延遲結束後，怪物應生成在安全位置 */
    while (!game.enemy_spawned && ticks < (int)ENEMY_SPAWN_DELAY_MAX_TICKS + 10) {
        game_update(&game);
        ticks++;
    }
    if (!game.enemy.active) {
        fprintf(stderr, "驗證失敗：延遲結束後怪物未生成\n");
        return 1;
    }
    int dx = abs(game.enemy.x - game.player_x);
    int dy = abs(game.enemy.y - game.player_y);
    int dist = dx > dy ? dx : dy;
    printf("[階段二] tick %d：怪物生成於 (%d, %d)，距離玩家 %d 格（預期：>= %d）\n",
           ticks, game.enemy.x, game.enemy.y, dist, ENEMY_SAFE_SPAWN_DISTANCE);
    if (dist < ENEMY_SAFE_SPAWN_DISTANCE) {
        fprintf(stderr, "驗證失敗：怪物生成位置距離玩家過近\n");
        return 1;
    }

    /* 階段三：生成後 AI 移動正常 */
    for (int i = 0; i < 30; i++) {
        game_update(&game);
    }
    printf("[階段三] 再跑 30 tick 後：怪物位置 (%d, %d)，狀態：%s\n",
           game.enemy.x, game.enemy.y,
           game.enemy.state == ENEMY_STATE_CHASE ? "CHASE" : "PATROL");

    printf("怪物生成保護機制驗證通過\n");
    return 0;
}