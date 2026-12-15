# ui-system（使用者介面）

> 分支：`feat/ui-system`
> 擁有目錄：`src/ui/`

## 任務
- 實作 HUD（生命、關卡、道具倒數）、主選單、過關／失敗／勝利畫面。
- 目前 HUD 與選單文字為 `src/core/game.c` 內的**佔位繪製**。

## 接手方式
1. 在 `src/ui/` 建立 `ui.h` / `ui.c`。
2. 把 `game.c` 的 `draw_hud()`、`draw_center_text()` 與各場景繪製移入此處。
3. 可擴充 `src/core/render.h` 提供的繪圖輔助（雙緩衝、圖塊、方塊）。

## 介面契約
詳見 `docs/CONTRACTS.md` 第 5 節。

## 注意
- 只能修改 `src/ui/`。要動 `src/core/` 請先與組長討論。
- 新增 `.c` / `.h` 後，記得加入 `Class_Final_Project.vcxproj`。