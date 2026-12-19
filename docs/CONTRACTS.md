# 團隊開發契約（CONTRACTS）

> 本文件定義 **PACMAN 風格迷宮遊戲** 的模組介面、目錄所有權與建置方式。
> 所有組員在開發前**必須先閱讀本文件**，並遵守「目錄所有權」規則，避免互相覆寫。

---

## 1. 技術選型

| 項目 | 選型 |
| --- | --- |
| 語言 | C（C11，`/std:c11`） |
| 圖形 | Win32 API + GDI（雙緩衝） |
| 編譯器 | MSVC（Visual Studio，Platform Toolset `v145`） |
| 字元集 | Unicode（`wWinMain`） |
| 外部相依 | **零**（只用 Windows SDK 內建函式庫） |

---

## 2. 目錄所有權（誰能改哪裡）

> **規則：只能修改自己負責的目錄。要動別人的目錄，先在群組裡討論。**

| 目錄 / 檔案 | 擁有者（分支） | 說明 |
| --- | --- | --- |
| `src/core/` | `feat/core-framework`（組長） | 核心框架：場景、關卡載入、道具、輸入、繪圖 |
| `src/main.c` | `feat/core-framework`（組長） | 視窗進入點與遊戲迴圈 |
| `src/levels/level_layouts.c` | `feat/level-design` | 5 關迷宮佈局資料 |
| `src/player/` | `feat/player-system` | 主角移動、碰撞、動畫（目前為 core 佔位） |
| `src/enemies/` | `feat/enemy-system` | 1 隻迷宮怪獸 AI（目前尚未實作） |
| `src/ui/` | `feat/ui-system` | HUD、選單、文字繪製（目前為 core 佔位） |
| `assets/sprites/` | `feat/art-assets` | 主角／怪獸／圖塊素材 |
| `Class_Final_Project.sln` / `.vcxproj` | `feat/core-framework`（組長） | 專案檔；新增 .c/.h 需同步加入 |
| `docs/` | 所有人 | 文件 |
| `tools/` | `feat/core-framework`（組長） | 驗證腳本 |

---

## 3. 全域常數（`src/core/config.h`）

| 常數 | 值 | 意義 |
| --- | --- | --- |
| `TILE_SIZE` | 24 | 單一圖塊邊長（像素） |
| `MAZE_COLS` / `MAZE_ROWS` | 21 / 19 | 迷宮欄數 / 列數 |
| `HUD_HEIGHT` | 48 | 底部 HUD 列高度（像素） |
| `WINDOW_WIDTH` / `WINDOW_HEIGHT` | 504 / 504 | 視窗客戶區尺寸 |
| `MAX_LEVELS` | 5 | 關卡總數 |
| `PLAYER_BASE_SPEED` | 120.0f | 主角基礎速度（像素/秒） |
| `SPEED_UP_DURATION` / `SPEED_DOWN_DURATION` | 5.0f | 加／減速持續秒數 |
| `SPEED_UP_MULTIPLIER` / `SPEED_DOWN_MULTIPLIER` | 1.6f / 0.5f | 加／減速倍率 |

---

## 4. 關卡佈局格式（`src/levels/level_layouts.c`）

- 每關為 `MAZE_ROWS`（19）個字串，每列長度**必須恰好** `MAZE_COLS`（21）字元。
- 每關**必須恰好**包含：1 個 `K`、1 個 `P`、2 個 `E`。

| 字元 | 圖塊 |
| --- | --- |
| `#` | 牆壁 |
| `.` | 空地（通道） |
| `K` | 鑰匙（**過關目標**，吃到即過關） |
| `+` | 加速道具 |
| `-` | 減速道具 |
| `P` | 主角起點 |
| `E` | 怪獸起點 |

> 修改佈局後請執行 `tools/validate_levels.ps1` 確認格式正確。

---

## 5. 核心介面契約

### 5.1 遊戲狀態（`src/core/game.h`）

```c
typedef enum {
    SCENE_MENU, SCENE_PLAYING, SCENE_LEVEL_CLEAR, SCENE_GAME_OVER, SCENE_VICTORY
} SceneType;

typedef struct {
    SceneType scene;
    int current_level;      // 目前關卡索引（0 起算）
    int lives;              // 剩餘生命
    LevelData level;        // 目前關卡資料
    ActiveEffect effect;    // 目前道具效果
    float player_x, player_y;  // 主角像素座標（左上角）
    float player_dir;          // 0 上 1 下 2 左 3 右，-1 靜止
} GameState;

void game_init(GameState *game);
void game_update(GameState *game, float dt);   // dt 為秒
void game_render(GameState *game, HDC hdc);
void game_handle_key(GameState *game, int vk_code);
```

> `player_x/y/dir` 為**佔位主角**欄位。`feat/player-system` 接手後可移入 `src/player/`，
> 但請保持 `game_update()` 的呼叫點，讓框架能端到端測試。

### 5.2 關卡（`src/core/level.h`）

```c
typedef enum {
    TILE_WALL, TILE_EMPTY, TILE_KEY, TILE_SPEED_UP,
    TILE_SPEED_DOWN, TILE_PLAYER_START, TILE_ENEMY_START
} TileType;

typedef struct {
    int cols, rows;
    TileType tiles[MAZE_ROWS][MAZE_COLS];
} LevelData;

int level_load(LevelData *out, int level_index);  // 成功 0，失敗 -1
int level_count(void);
```

### 5.3 道具（`src/core/item.h`）

```c
typedef enum { EFFECT_NONE, EFFECT_SPEED_UP, EFFECT_SPEED_DOWN } EffectType;

typedef struct {
    EffectType type;
    float remaining;   // 剩餘秒數
    float duration;    // 總秒數（HUD 顯示用）
} ActiveEffect;

void item_reset(ActiveEffect *effect);
void item_apply(ActiveEffect *effect, EffectType type, float duration);
void item_update(ActiveEffect *effect, float dt);
float item_speed_multiplier(const ActiveEffect *effect);  // 1.0 正常
```

> `feat/player-system` 拾取 `+`／`-` 時呼叫 `item_apply()`；
> 計算移動速度時使用 `PLAYER_BASE_SPEED * item_speed_multiplier(&effect)`。

### 5.4 輸入（`src/core/input.h`）

```c
typedef struct { int up, down, left, right; } InputState;

void input_update(void);                 // 每幀呼叫一次
const InputState *input_get(void);       // 唯讀取得目前狀態
```

> 支援方向鍵與 WASD。`input_update()` 需在 `game_update()` 之前呼叫。

### 5.5 繪圖（`src/core/render.h`）

```c
int  render_begin(HWND hwnd, HDC *back_dc, HBITMAP *back_bmp, HDC *mem_dc);
void render_end(HWND hwnd, HDC back_dc, HBITMAP back_bmp, HDC mem_dc);
void render_tile(HDC hdc, TileType tile, int px, int py);
void render_maze(HDC hdc, const LevelData *level);
void render_block(HDC hdc, float x, float y, float size, COLORREF color);
```

> **雙緩衝契約**：`render_begin()` 建立與視窗同大小的雙緩衝；
> `render_end()` 只釋放 DC，**不釋放點陣圖**（點陣圖以 static 跨幀重用）。
> `feat/ui-system` 可在此擴充 HUD 與選單繪製。

---

## 6. 遊戲流程

```
MENU ──Enter──> PLAYING ──吃到 K──> LEVEL_CLEAR ──Enter──> 下一關 PLAYING
                  │                                        │
                  └──（被怪獸抓到）──> GAME_OVER            └──第 5 關──> VICTORY
                        │                                        │
                        └──Enter──> MENU <────────Enter───────────┘
```

- **過關條件**：吃到該關唯一的 `K`（**不是**吃光豆子）。
- **ESC**：在 `main.c` 的 WndProc 直接結束程式（不經 `game_handle_key`）。

---

## 7. 建置方式

### 7.1 用 Visual Studio（推薦）

1. 開啟 `Class_Final_Project.sln`。
2. 選擇 `x64 / Debug`（或 `Release`）。
3. `F5` 執行或 `Ctrl+Shift+B` 建置。

### 7.2 用 MSBuild（命令列）

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" `
    Class_Final_Project.vcxproj /p:Configuration=Debug /p:Platform=x64
```

產出位置：`build\Debug\Class_Final_Project.exe`

### 7.3 新增原始檔時

**必須**同步把 `.c` / `.h` 加入 `Class_Final_Project.vcxproj` 的
`<ItemGroup>`（`ClCompile` / `ClInclude`），否則不會被編譯。
`src` 已加入 `AdditionalIncludeDirectories`，因此可用 `#include "core/game.h"` 這種路徑。

---

## 8. 驗證腳本

```powershell
# 驗證 5 關迷宮格式（每列長度、K/P/E 數量）
powershell -ExecutionPolicy Bypass -File tools\validate_levels.ps1
```

---

## 9. Git 工作流程（見 `AGENTS.md`）

- **禁止**直接修改 `main`。
- 每個功能開獨立分支：`<type>/<簡短英文名>`。
- Commit 訊息：`[Type]: 簡短描述`（繁體中文，50 字內）。
- Commit 前必須通過建置 + `git status` / `git diff` 檢查。
- PR 交由人工審查後才合併。

> **注意**：其他 5 個分支目前仍指向初始 commit，**尚未包含本框架**。
> 各組員開發前請先 `git fetch` 並 `git merge origin/feat/core-framework`（或 rebase）
> 以取得 `src/core/` 基礎結構。