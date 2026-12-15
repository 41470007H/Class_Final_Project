# player-system（主角系統）

> 分支：`feat/player-system`
> 擁有目錄：`src/player/`

## 任務
- 實作主角的移動、碰撞與（日後）動畫。
- 目前主角邏輯為 `src/core/game.c` 內的**佔位方塊**，可四向移動、與牆碰撞、吃道具。

## 接手方式
1. 在 `src/player/` 建立 `player.h` / `player.c`。
2. 把 `GameState` 的 `player_x/y/dir` 相關邏輯移入此處（或改用自有的 `Player` 結構）。
3. 保持 `game_update()` 的呼叫點，讓框架能端到端測試。
4. 拾取 `+`／`-` 道具時呼叫 `item_apply()`；速度用
   `PLAYER_BASE_SPEED * item_speed_multiplier(&effect)`。

## 介面契約
詳見 `docs/CONTRACTS.md` 第 5 節。

## 注意
- 只能修改 `src/player/`。要動 `src/core/` 請先與組長討論。
- 新增 `.c` / `.h` 後，記得加入 `Class_Final_Project.vcxproj`。