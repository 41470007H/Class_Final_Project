# 關卡改版串接說明（instruction.md）

> 本文件整理「每關 1 隻怪獸 + 新增目的地 D + 兩段式過關」改版所需修改的**所有檔案與細節**。
> 佈局資料（`level_layouts.c`）**已完成**；本文件描述**尚待 core 團隊串接**的部分。
> 依 `docs/CONTRACTS.md` 的目錄所有權規則，`src/core/`、`tools/`、`docs/` 需由對應擁有者修改。

---

## 0. 改版目標摘要

| 項目 | 舊行為 | 新行為 |
| --- | --- | --- |
| 每關怪獸 E 數量 | 2 隻 | **1 隻** |
| 目的地標記 | 無 | **新增字元 `D`**（每關恰好 1 個） |
| 過關判定 | 吃到 K（鑰匙）即過關 | **兩段式：先吃 K 解鎖 → 再走到 D 才過關** |
| 每關固定元素 | 1 P、1 K、2 E | **1 P、1 K、1 E、1 D** |

**佈局格式（不變）**：每關 19 列（`MAZE_ROWS`）、每列 21 字元（`MAZE_COLS`）。
**字元對照**：`#` 牆、`.` 空地、`K` 鑰匙、`+` 加速、`-` 減速、`P` 主角起點、`E` 怪獸起點、**`D` 目的地**。

---

## 1. 已完成（level-design 團隊）

### ✅ `src/levels/level_layouts.c`
- 5 關佈局全部改完：每關恰好 **1 個 P、1 個 K、1 個 E、1 個 D**。
- 每關移除 1 隻 E、保留 1 隻；在原 E 附近或空廊加入 D。
- **第 2 關**：打通 1 格牆（第 15 列 col 6，`#`→`.`），讓左下口袋的 K 連回主迷宮。
- **第 4 關**：在對稱直廊間加入交錯橫向開口，把isolated 長廊串成單一流動路徑。
- 檔頭註解已更新（新增 `D 目的地`、數量說明、兩段式過關流程）。
- 已用 BFS 洪水填充驗證：5 關的 K、D、E 從 P 起點**全部可達**；每列皆為 21 字元、每關 19 列。

> ⚠️ 因目前**只改了 `level_layouts.c`**，`level.c` 仍強制「恰好 2 隻 E」，
> 所以 `level_load()` 會回傳 -1、**關卡無法載入、遊戲無法執行**。
> 必須完成以下第 2～7 項，遊戲才能實際跑起來。

---

## 2. 待修改（core 團隊 — `feat/core-framework`）

### 🔧 2.1 `src/core/level.h` — 新增目的地圖塊類型

`TileType` 列舉目前沒有目的地。在 `TILE_ENEMY_START` 之後新增一個類型：

```c
/* 圖塊類型：對應關卡佈局字元
 *   # 牆壁  . 空地  K 鑰匙  + 加速  - 減速  P 主角起點  E 怪獸起點  D 目的地 */
typedef enum {
    TILE_WALL = 0,
    TILE_EMPTY,
    TILE_KEY,
    TILE_SPEED_UP,
    TILE_SPEED_DOWN,
    TILE_PLAYER_START,
    TILE_ENEMY_START,
    TILE_DESTINATION      /* ← 新增：目的地 D */
} TileType;
```

> 注意：列舉值以「列出的順序」自動遞增，新增在**尾端**不會影響既有數值，最安全。

---

### 🔧 2.2 `src/core/level.c` — 字元對應 + 載入驗證

**(a) `char_to_tile()` 新增 `D` 分支**（目前 `D` 會落入 `default` 被當成空地）：

```c
static TileType char_to_tile(char c)
{
    switch (c) {
    case '#': return TILE_WALL;
    case '.': return TILE_EMPTY;
    case 'K': return TILE_KEY;
    case '+': return TILE_SPEED_UP;
    case '-': return TILE_SPEED_DOWN;
    case 'P': return TILE_PLAYER_START;
    case 'E': return TILE_ENEMY_START;
    case 'D': return TILE_DESTINATION;   /* ← 新增 */
    default:  return TILE_EMPTY;
    }
}
```

**(b) `level_load()` 計數與驗證**：目前只數 key/player/enemy，且要求 `enemy_count != 2`。
需新增 `dest_count`，並把怪獸條件改成 **1**、加入 **D 恰好 1 個**：

```c
int level_load(LevelData *out, int level_index)
{
    int r, c;
    int key_count = 0, player_count = 0, enemy_count = 0, dest_count = 0;  /* ← 加 dest_count */
    const char *const *layout;

    if (out == NULL || level_index < 0 || level_index >= g_level_layout_count)
        return -1;

    layout = g_level_layouts[level_index];
    out->cols = MAZE_COLS;
    out->rows = MAZE_ROWS;

    for (r = 0; r < MAZE_ROWS; r++) {
        const char *row = layout[r];
        size_t len = strlen(row);

        if (len != (size_t)MAZE_COLS)
            return -1;

        for (c = 0; c < MAZE_COLS; c++) {
            TileType t = char_to_tile(row[c]);
            if (t == TILE_KEY) key_count++;
            else if (t == TILE_PLAYER_START) player_count++;
            else if (t == TILE_ENEMY_START) enemy_count++;
            else if (t == TILE_DESTINATION) dest_count++;   /* ← 新增 */
            out->tiles[r][c] = t;
        }
    }

    /* 驗證：每關恰好 1 把鑰匙、1 個主角起點、1 個怪獸起點、1 個目的地 */
    if (key_count != 1 || player_count != 1 || enemy_count != 1 || dest_count != 1)
        return -1;

    return 0;
}
```

> 關鍵變更：`enemy_count != 2` → `enemy_count != 1`，並新增 `dest_count != 1`。
> 不改這裡，5 關佈局會全部載入失敗（回傳 -1）。

---

### 🔧 2.3 `src/core/game.c` — 兩段式過關判定（最核心）

目前邏輯（`game_update()` 內，約 line 122–137）：**吃到 K 立刻切場景**（VICTORY / LEVEL_CLEAR）。
需改成「**先吃 K 標記已解鎖 → 再走到 D 才過關**」。

**做法**：在 `GameState` 加一個旗標 `key_collected`（見 2.4），並改寫圖塊偵測區塊。

**(a) 吃 K：只標記、不切場景**

```c
if (t == TILE_KEY) {
    game->level.tiles[pr][pc] = TILE_EMPTY;
    game->key_collected = 1;          /* ← 只標記已解鎖，不再立刻過關 */
}
```

**(b) 走到 D：需「已吃 K」才過關**

```c
else if (t == TILE_DESTINATION) {
    if (game->key_collected) {        /* ← 兩段式：先吃 K 才能過 D */
        if (game->current_level + 1 >= level_count())
            game->scene = SCENE_VICTORY;
        else
            game->scene = SCENE_LEVEL_CLEAR;
    }
    /* 若尚未吃 K，走到 D 不做任何事（或可提示「需要鑰匙」） */
}
```

**(c) 加速／減速分支保持不變**（仍吃到即套用並轉空地）。

> 建議：可考慮在「未吃 K 就踩到 D」時給玩家提示（例如 HUD 顯示「Find the key first」），
> 但非必需，依組長需求決定。

---

### 🔧 2.4 `src/core/game.h` — 新增狀態旗標

`GameState` 需新增 `key_collected` 旗標，並確保**每關載入時重置**：

```c
typedef struct {
    SceneType scene;
    int current_level;
    int lives;
    LevelData level;
    ActiveEffect effect;
    int key_collected;                /* ← 新增：本關是否已吃到 K（0/1） */
    float player_x;
    float player_y;
    float player_dir;
} GameState;
```

**重置位置**：在 `game_load_level()`（`game.c` 約 line 36–62）載入關卡後、
尋找 P 起點之前或之後，加上：

```c
game->key_collected = 0;
```

> `game_init()` 已用 `memset(game, 0, ...)`，初始即為 0，無需另改。

---

### 🔧 2.5 `src/core/render.c` — 目的地圖塊配色

`render_tile()`（約 line 104–113）的 `switch` 需為 `TILE_DESTINATION` 加顏色，
否則會落入 `default` 被畫成黑色空地、玩家看不出目的地：

```c
switch (tile) {
case TILE_WALL:        color = RGB(40, 40, 120);  break;  /* 深藍牆 */
case TILE_EMPTY:       color = RGB(0, 0, 0);      break;  /* 黑色空地 */
case TILE_KEY:         color = RGB(255, 215, 0);  break;  /* 金色鑰匙 */
case TILE_SPEED_UP:    color = RGB(0, 200, 255);  break;  /* 青色加速 */
case TILE_SPEED_DOWN:  color = RGB(255, 80, 0);   break;  /* 橙色減速 */
case TILE_DESTINATION: color = RGB(0, 255, 120);  break;  /* ← 新增：綠色目的地（可自行配色） */
case TILE_PLAYER_START:
case TILE_ENEMY_START:
default:               color = RGB(0, 0, 0);      break;
}
```

> 顏色僅為建議（此處用綠色代表「終點」）。可與 art-assets 團隊討論最終配色。
> 若希望「未解鎖時顯示灰色、吃 K 後變亮」，需在GameState 帶入 `key_collected` 到繪圖層，屬進階需求。

---

## 3. 待修改（工具與文件 — 對應擁有者）

### 🔧 3.1 `tools/validate_levels.ps1` — 同步驗證規則

目前檢查「1 P、1 K、**2 E**」，且**沒有 D 檢查**。需改成「1 P、1 K、1 E、1 D」：

```powershell
# 第 2 行註解：
# Checks: each level has 19 rows, each row is 21 chars, each level has exactly 1 P, 1 K, 1 E, 1 D

# 計數區塊（約 line 21–27）新增 dCount：
    $pCount = 0; $kCount = 0; $eCount = 0; $dCount = 0
    for ($i = 0; $i -lt $rows.Count; $i++) {
        $row = $rows[$i]
        if ($row.Length -ne 21) { $issues += "row $i length = $($row.Length) (expected 21): '$row'" }
        $pCount += ([regex]::Matches($row, 'P')).Count
        $kCount += ([regex]::Matches($row, 'K')).Count
        $eCount += ([regex]::Matches($row, 'E')).Count
        $dCount += ([regex]::Matches($row, 'D')).Count
    }
    if ($pCount -ne 1) { $issues += "P count = $pCount (expected 1)" }
    if ($kCount -ne 1) { $issues += "K count = $kCount (expected 1)" }
    if ($eCount -ne 1) { $issues += "E count = $eCount (expected 1)" }   # ← 2 改 1
    if ($dCount -ne 1) { $issues += "D count = $dCount (expected 1)" }   # ← 新增
```

> 建議一併新增「連通性檢查」（BFS：從 P 出發，K/D/E 需全部可達），
> 避免未來佈局改動又出現isolated 區域。屬加分項，非強制。

---

### 🔧 3.2 `src/core/level_layouts.h` — 更新註解

檔頭字元對照註解（約 line 11–19）需更新怪獸數量並補上 D：

```c
/* 字元對照：
 *   #  牆壁
 *   .  空地（通道）
 *   K  鑰匙（每關恰好 1 個）
 *   +  加速道具
 *   -  減速道具
 *   P  主角起點（每關恰好 1 個）
 *   E  怪獸起點（每關恰好 1 個）      ← 由 2 個改為 1 個
 *   D  目的地（每關恰好 1 個）         ← 新增
 *
 * 過關流程：先吃 K 解鎖，再走到 D 即過關。
 */
```

> 此為純註解，不影響編譯，但為維持文件與實作一致，建議一併更新。

---

### 🔧 3.3 `docs/CONTRACTS.md` — 更新佈局格式說明

文件中描述佈局格式與字元對照的段落，需同步：
- 怪獸數量由「2 隻」改為「1 隻」。
- 新增字元 `D`（目的地）說明。
- 補上「兩段式過關：先吃 K → 再走到 D」的流程描述。

> 此為團隊契約文件，所有人可改 `docs/`，但修改前建議在群組告知，避免認知落差。

---

## 4. 修改檔案總覽

| # | 檔案 | 擁有者 | 修改重點 | 必要性 |
| --- | --- | --- | --- | --- |
| 1 | `src/levels/level_layouts.c` | level-design | 5 關佈局（1P/1K/1E/1D）+ 連通性修正 | ✅ **已完成** |
| 2 | `src/core/level.h` | core（組長） | `TileType` 新增 `TILE_DESTINATION` | 🔴 必要 |
| 3 | `src/core/level.c` | core（組長） | `char_to_tile` 加 `D`；驗證改 1E + 1D | 🔴 必要 |
| 4 | `src/core/game.h` | core（組長） | `GameState` 新增 `key_collected` 旗標 | 🔴 必要 |
| 5 | `src/core/game.c` | core（組長） | 兩段式過關判定；載入時重置旗標 | 🔴 必要 |
| 6 | `src/core/render.c` | core（組長） | `TILE_DESTINATION` 配色 | 🟡 建議（否則目的地 invisible） |
| 7 | `src/core/level_layouts.h` | core（組長） | 更新字元註解 | 🟢 文件一致 |
| 8 | `tools/validate_levels.ps1` | tools 擁有者 | E 檢查 2→1、新增 D 檢查 | 🟡 建議 |
| 9 | `docs/CONTRACTS.md` | 所有人 | 更新格式與流程說明 | 🟢 文件一致 |

> 🔴 必要＝不改遊戲無法執行／功能錯誤；🟡 建議＝不改可跑但體驗/維護有缺陷；🟢 文件＝維持一致性。

---

## 5. 建議執行順序

1. **core 先改 2→3→4→5**（型別 → 載入 → 狀態 → 邏輯），這四步是「能動」的最小集合。
2. 改 **6（render）**，讓目的地可見、可玩。
3. 跑 **`tools/validate_levels.ps1`**（先完成 8 的修改）確認 5 關格式全過。
4. 編譯執行，手動測試：
   - 走到 D 但**還沒吃 K** → 不過關（符合兩段式）。
   - 吃 K 後再走回 D → 過關進下一關。
   - 第 2、4 關：K、D、E 都能實際走到（連通性）。
5. 最後更新 **7、9** 文件，保持團隊認知一致。

---

## 6. 備註

- 本環境**無 git**，無法走分支／commit／PR 流程；`level_layouts.c` 的變更尚未提交。
- 所有修改需遵守 `docs/CONTRACTS.md` 的**目錄所有權**規則，跨目錄修改前先在群組討論。
- 新增/刪除 `.c`／`.h` 檔時，需同步更新 `Class_Final_Project.sln` / `.vcxproj`（core 擁有）。
  本次改版**未新增檔案**，故不涉及專案檔變更。