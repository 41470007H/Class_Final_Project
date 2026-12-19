# art-assets（美術素材）

> 分支：`feat/art-assets`
> 擁有目錄：`assets/sprites/`

## 任務
- 準備主角、1 隻怪獸、圖塊（牆／空地／鑰匙／道具）的素材。
- **實作方式：GDI 繪圖指令**（零外部相依，不使用圖片檔）。
  - 主角：`render_player()`（吃豆人造型，依移動方向張口）— `src/core/render.c`
  - 怪獸：`render_enemy()`（Ghost 造型）— `src/core/render.c`
  - 圖塊：`render_tile()`（磚牆、鑰匙、加速閃電、減速箭頭）— `src/core/render.c`

## 素材格式建議
- 由於使用 GDI，建議使用 **點陣圖（.bmp）** 或 **圖示（.ico）**，
  或以 GDI 繪圖指令直接畫出（不需外部檔案）。
- 若要用圖片檔，需引入 GDI+ 或自行解析，**這會增加相依性**，
  與「零外部相依」原則衝突，請先與組長討論。

## 注意
- 只能修改 `assets/sprites/`。
- 素材若需被程式載入，請先與組長討論載入方式與路徑契約。