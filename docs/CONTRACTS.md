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
| `src/player/` | `feat/player-system` | 主角移動、碰撞、拾取、繪製（已實作） |
| `src/enemies/` | `feat/enemy-ai` | 1 隻迷宮怪獸 AI（已實作：PATROL／CHASE） |
| `src/ui/` | `feat/ui-system` | HUD、選單、文字繪製（已實作） |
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
- 每關**必須恰好**包含：1 個 `K`、1 個 `P`、1 個 `E`、1 個 `D`。

| 字元 | 圖塊 |
| --- | --- |
| `#` | 牆壁 |
| `.` | 空地（通道） |
| `K` | 鑰匙（吃到解鎖目的地，圖塊轉為空地） |
| `+` | 加速道具 |
| `-` | 減速道具 |
| `P` | 主角起點 |
| `E` | 怪獸起點 |
| `D` | 目的地（**過關目標**；拾取 `K` 後踩上才過關，圖塊保留） |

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
    Player player;          // 主角狀態（邏輯見 src/player/）
    int key_collected;      // 本關是否已拾取 K（1=已解鎖目的地）
    Enemy enemy;            // 怪獸狀態（邏輯見 src/enemies/）
} GameState;

void game_init(GameState *game);
void game_update(GameState *game, float dt);   // dt 為秒
void game_render(GameState *game, HDC hdc);
void game_handle_key(GameState *game, int vk_code);
```

> `game_update()` 的職責：呼叫 `player_update()` 取得拾取結果、以 `key_collected`
> 把關目的地過關、呼叫 `enemy_update()` 並做命中判定（命中扣命、歸零進
> `SCENE_GAME_OVER`、否則重載本關）。

### 5.2 關卡（`src/core/level.h`）

```c
typedef enum {
    TILE_WALL, TILE_EMPTY, TILE_KEY, TILE_SPEED_UP,
    TILE_SPEED_DOWN, TILE_PLAYER_START, TILE_ENEMY_START,
    TILE_DESTINATION
} TileType;

typedef struct {
    int cols, rows;
    TileType tiles[MAZE_ROWS][MAZE_COLS];
} LevelData;

int level_load(LevelData *out, int level_index);  // 成功 0，失敗 -1
int level_count(void);
```

> `level_load()` 驗證每關恰好 1 個 `P`、`K`、`E`、`D`，格式錯誤回傳 -1。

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
void render_player(HDC hdc, float x, float y, float size, int dir);
void render_enemy(HDC hdc, float x, float y, float size);
```

> **雙緩衝契約**：`render_begin()` 建立與視窗同大小的雙緩衝；
> `render_end()` 只釋放 DC，**不釋放點陣圖**（點陣圖以 static 跨幀重用）。
> 主角與怪獸的實際繪製分別由 `player_render()`（src/player/）與
> `render_enemy()`（Ghost 造型）負責。

### 5.6 主角（`src/player/player.h`）

```c
typedef struct {
    float x, y;        // 像素座標（左上角）
    PlayerDir dir;     // 0 上 1 下 2 左 3 右，-1 靜止
    float anim_timer;  // 動畫計時器（秒）
    int anim_frame;    // 目前動畫幀
} Player;

void player_init(Player *p, float x, float y);
void player_spawn(Player *p, LevelData *level);  // 找 P 起點並轉為空地
TileType player_update(Player *p, LevelData *level,
                       const InputState *in, ActiveEffect *effect, float dt);
void player_render(const Player *p, HDC hdc);
```

> `player_update()` 回傳本幀拾取到的圖塊類型（`TILE_EMPTY` 表示未拾取）：
> - `TILE_KEY`／`TILE_SPEED_UP`／`TILE_SPEED_DOWN`：圖塊已清除；`K` 由 game 層
>   標記 `key_collected`，`+`／`-` 已內部呼叫 `item_apply()`。
> - `TILE_DESTINATION`：踩在目的地上（**圖塊保留**）；是否過關由 game 層以
>   `key_collected` 決定。
>
> 移動速度為 `PLAYER_BASE_SPEED * item_speed_multiplier(&effect)`；
> 碰撞採**軸向分離**（先 X 後 Y，可沿牆滑行）。

### 5.7 怪獸（`src/enemies/enemy.h`）

```c
typedef enum { ENEMY_STATE_PATROL = 0, ENEMY_STATE_CHASE } EnemyState;

typedef struct {
    int x, y;              // tile 座標
    EnemyDirection dir;    // 目前移動方向
    EnemyState state;      // PATROL／CHASE
    bool active;           // false = 未生成／已移除
    float step_interval;   // 每幾秒移動一步（ENEMY_STEP_INTERVAL = 0.35f）
    float move_timer;      // 移動計時器（累加 dt 達 step_interval 即走一步）
} Enemy;

void enemy_spawn(Enemy *enemy, int x, int y);   // 在 (x, y) tile 生成
void enemy_update(Enemy *enemy, const LevelData *level,
                  int player_tile_x, int player_tile_y, float dt);
bool enemy_hits_player(const Enemy *enemy, int player_tile_x, int player_tile_y);
```

> AI 契約：
> - 每關恰好 1 隻怪獸，起點以 `E`（`TILE_ENEMY_START`）標記。
> - 狀態切換：主角與怪獸**切比雪夫距離 ≤ `ENEMY_SIGHT_RANGE`（5）**時 CHASE，
>   否則 PATROL。
> - CHASE：BFS 尋路追擊；不可達時退化為貪心一步。PATROL：隨機選擇且避免回頭。
> - 可行走判定：**非 `TILE_WALL` 皆可走**；四面皆牆時原地不動。
> - 移動節流：每 `step_interval`（0.35 秒）走一步（慢於主角 5 tiles/s）。
> - 命中判定：怪獸所在圖塊與主角**中心點**所在圖塊相同（由 game 層判定並扣命）。

### 5.8 UI（`src/ui/ui.h`）

```c
void ui_draw_hud(HDC hdc, const GameState *game);  // 關卡、生命、道具倒數、鑰匙狀態
void ui_draw_menu(HDC hdc);
void ui_draw_level_clear(HDC hdc);
void ui_draw_game_over(HDC hdc);
void ui_draw_victory(HDC hdc);
```

> `game_render()` 依場景呼叫對應函式；迷宮與主角仍由 core／player 繪製，
> UI 只負責文字與覆蓋層。

---

## 6. 遊戲流程

```
MENU ──Enter──> PLAYING ──吃 K 解鎖，再踩 D──> LEVEL_CLEAR ──Enter──> 下一關 PLAYING
                  │                                          │
                  └──被怪獸命中：lives-- ──> 重載本關          └──第 5 關──> VICTORY
                        │                                        │
                        └──lives 歸零──> GAME_OVER               │
                                              │                  │
                                              └──Enter──> MENU <─┘
```

- **過關條件**（兩段式）：先吃到該關唯一的 `K`（`key_collected = 1`）解鎖目的地，
  再走到 `D` 才過關（**不是**吃光豆子，也不是只吃 `K`）。
- **被怪獸命中**：`lives--`；歸零進 `SCENE_GAME_OVER`，否則重載目前關卡
  （重置主角、怪獸、道具與 `key_collected`）。
- **五關全破**：進入 `SCENE_VICTORY`。
- **ESC**：在 `main.c` 的 WndProc 直接結束程式（不經 `game_handle_key`）。

---

## 7. 建置方式

### 7.1 用 Visual Studio（推薦）

1. 開啟 `Class_Final_Project.sln`。
2. 選擇 `x64 / Debug`（或 `Release`）。
3. `F5` 執行或 `Ctrl+Shift+B` 建置。

### 7.2 用 MSBuild（命令列）

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" `
    Class_Final_Project.vcxproj /p:Configuration=Debug /p:Platform=x64
```

> 本機若僅安裝 VS 2022（Toolset `v143`）而專案指定 `v145`，可加
> `/p:PlatformToolset=v143` 覆寫（不改 vcxproj）。

產出位置：`build\Debug\Class_Final_Project.exe`

### 7.3 新增原始檔時

**必須**同步把 `.c` / `.h` 加入 `Class_Final_Project.vcxproj` 的
`<ItemGroup>`（`ClCompile` / `ClInclude`），否則不會被編譯。
`src` 已加入 `AdditionalIncludeDirectories`，因此可用 `#include "core/game.h"` 這種路徑。

---

## 8. 驗證腳本

```powershell
# 驗證 5 關迷宮格式（每列長度、K/P/E/D 數量各恰好 1）
powershell -ExecutionPolicy Bypass -File tools\validate_levels.ps1
```

---

## 9. Git 工作流程（見 `AGENTS.md`）

- **禁止**直接修改 `main`。
- 每個功能開獨立分支：`<type>/<簡短英文名>`。
- Commit 訊息：`[Type]: 簡短描述`（繁體中文，50 字內）。
- Commit 前必須通過建置 + `git status` / `git diff` 檢查。
- PR 交由人工審查後才合併。

> **整合狀態**：各功能分支（`feat/art-assets`、`fix/doorway-stuck`、`feat/player-system`、
> `feat/ui-system`、`feat/level-design`、`feat/enemy-ai`）已於 `feat/integration` 分支
> 以真正 `git merge` 整合完成，並通過建置與關卡驗證。`main` 仍保持初始狀態，
> 待 PR 人工審查後才合併。