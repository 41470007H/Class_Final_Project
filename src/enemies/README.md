# enemy-system（怪獸系統）

> 分支：`feat/enemy-system`
> 擁有目錄：`src/enemies/`

## 任務
- 實作 **1 隻迷宮怪獸** 的 AI（取代原本的「幽靈」設定）。
- 怪獸起點以 `E` 標記在關卡佈局中（每關恰好 1 個）。

## 現況
- 關卡載入已支援 `TILE_ENEMY_START`（`E`），但**尚未實作怪獸行為**。
- `src/core/game.c` 目前只把 `E` 視為起點標記，沒有生成怪獸物件。

## 接手方式
1. 在 `src/enemies/` 建立 `enemy.h` / `enemy.c`。
2. 定義 `Enemy` 結構（座標、方向、AI 狀態）。
3. 在 `game_load_level()` 時讀取 `TILE_ENEMY_START` 生成 1 隻怪獸。
4. 在 `game_update()` 中更新怪獸移動與碰撞判定。

## 介面契約
詳見 `docs/CONTRACTS.md` 第 5 節。

## 注意
- 只能修改 `src/enemies/`。要動 `src/core/` 請先與組長討論。
- 新增 `.c` / `.h` 後，記得加入 `Class_Final_Project.vcxproj`。