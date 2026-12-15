/*
 * main.c - 骨架驗證程式
 *
 * 載入含 'E'（TILE_ENEMY_START）的示範關卡，跑數個 tick，
 * 確認怪獸生成與 AI 移動正常。非完整遊戲。
 */
#include <stdio.h>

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

    printf("關卡載入成功：怪獸起點 (%d, %d)，玩家 (%d, %d)\n",
           game.enemy.x, game.enemy.y, game.player_x, game.player_y);

    for (int i = 0; i < 30; i++) {
        game_update(&game);
    }

    printf("30 tick 後怪獸位置：(%d, %d)，狀態：%s\n",
           game.enemy.x, game.enemy.y,
           game.enemy.state == ENEMY_STATE_CHASE ? "CHASE" : "PATROL");
    return 0;
}
