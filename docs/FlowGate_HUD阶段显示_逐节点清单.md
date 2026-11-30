# W_HUD 显示策略（按关卡）—— 逐节点清单

> 本文以你给的 `UI显示设置.txt` 为准，**替代**上一版“按阶段显隐 + `bFormallyAwakened`”的方案。
> 结论：HUD 里每个控件“在哪张图出现”，由一张**策略数据表**决定；按键只管“开关”，不管“这张图能不能开”。

---

## 0. 最终统一表

“—”＝该关卡完全不出现（保持 `Collapsed`，连按键也不响应）。
`P/O/B/M`＝该图允许按键开关，默认折叠，按一下打开。

| 关卡 | LevelBar | SkillBar | BossBar | AttrChange | QuestTracker | Inventory | QuestResult | StatsPanel | PauseMenu |
|---|---|---|---|---|---|---|---|---|---|
| LoginScreenMap | — | — | — | — | — | — | — | — | — |
| AwakingMap | — | — | — | — | — | — | — | B | M |
| WarriorMap | P | 显示 | 显示（有 Boss 时） | 显示 | — | — | — | B | M |
| MageMap | P | 显示 | 显示（有 Boss 时） | 显示 | — | — | — | B | M |
| BeasTamerMap | P | 显示 | 显示（有 Boss 时） | 显示 | — | — | — | B | M |
| OfficialAwakeningMap | P | — | — | — | — | O | — | B | M |
| CollectQuestMap | P | — | — | — | 显示 | O | 弹窗（成败时） | B | M |
| AcademyMap | P | — | — | — | — | O | — | B | M |

> `QuestTracker` 虽然是在 `OfficialAwakeningMap` 碰 cube 接任务，但面板**只在 `CollectQuestMap` 出现**；正式觉醒图里不显示。
> `SkillBar / BossBar / AttrChange` 在战斗图里**全程显示**，不做“进战斗才弹”的额外判定。

---

## 1. 先建数据结构（两张资产，纯蓝图，不改 C++）

### 1.1 蓝图结构 `FMyHudPolicy`

内容浏览器 → 右键 → 蓝图 → **结构（Structure）**，命名 `FMyHudPolicy`，加 9 个 Boolean：

| 字段 | 含义 |
|---|---|
| `AllowLevelBar` | 这张图允许按 P 开等级条 |
| `AllowSkillBar` | 这张图显示技能栏 |
| `AllowBossBar` | 这张图允许 Boss 血条出现 |
| `AllowAttributeChange` | 这张图显示属性变化面板 |
| `AllowQuestTracker` | 这张图显示任务追踪 |
| `AllowInventory` | 这张图允许按 O 开背包 |
| `AllowQuestResult` | 这张图允许任务结果弹窗 |
| `AllowStatsPanel` | 这张图允许按 B 开属性面板 |
| `AllowPauseMenu` | 这张图允许按 M 开暂停菜单 |

### 1.2 数据表 `DT_HudPolicy`

内容浏览器 → 右键 → 其他 → **数据表（Data Table）** → 行结构选 `FMyHudPolicy`。

**行名必须和关卡文件名一模一样**（大小写一致，不带 `.umap`）。建 8 行，按第 0 节的表填：

| 行名 | AllowLevelBar | AllowSkillBar | AllowBossBar | AllowAttributeChange | AllowQuestTracker | AllowInventory | AllowQuestResult | AllowStatsPanel | AllowPauseMenu |
|---|---|---|---|---|---|---|---|---|---|
| `LoginScreenMap` | ✗ | ✗ | ✗ | ✗ | ✗ | ✗ | ✗ | ✗ | ✗ |
| `AwakingMap` | ✗ | ✗ | ✗ | ✗ | ✗ | ✗ | ✗ | ✓ | ✓ |
| `WarriorMap` | ✓ | ✓ | ✓ | ✓ | ✗ | ✗ | ✗ | ✓ | ✓ |
| `MageMap` | ✓ | ✓ | ✓ | ✓ | ✗ | ✗ | ✗ | ✓ | ✓ |
| `BeasTamerMap` | ✓ | ✓ | ✓ | ✓ | ✗ | ✗ | ✗ | ✓ | ✓ |
| `OfficialAwakeningMap` | ✓ | ✗ | ✗ | ✗ | ✗ | ✓ | ✗ | ✓ | ✓ |
| `CollectQuestMap` | ✓ | ✗ | ✗ | ✗ | ✓ | ✓ | ✓ | ✓ | ✓ |
| `AcademyMap` | ✓ | ✗ | ✗ | ✗ | ✗ | ✓ | ✗ | ✓ | ✓ |

> 以后加新关卡＝加一行；**没配行的关卡会自动全部隐藏**（查不到行 → 结构全 false），不会冒出 UI。
> `DT_HudPolicy` 放哪都行，建议 `Content/UMG/` 下，方便找。

---

## 2. 改 `W_HUD`

### 2.1 新增变量 `Policy`

| 项 | 值 |
|---|---|
| 类型 | `FMyHudPolicy` |
| 默认值 | 全空（结构默认即全 false） |
| Instance Editable | 不勾 |

### 2.2 新增函数 `ApplyMapPolicy`（核心，只写这一个地方）

**第 1 步：查表，存进 `Policy`**

```
FunctionEntry.then
  → Get Current Level Name（Remove Prefix = 打勾）
        ReturnValue → Conv_StringToName → Get Data Table Row.RowName
  → Get Data Table Row（Data Table = DT_HudPolicy）
        ├ Row Found     → SET Policy = Out Row
        └ Row Not Found → SET Policy = Out Row      ← 两个 exec 接同一个 SET 合法
  ↓
SET Policy.then → 接第 2 步
```

> `Row Not Found` 必须也接上：查不到行时 `Out Row` 是全 false 的默认结构，接上去正好“全部收起”。不接的话这条链直接断，屏幕上保持上一张图的样子。

**第 2 步：拆结构，逐个控件设可见性**

`Policy` 是**结构体**，不能直接喂给 Select。先 `Break ST_MyHudPolicy` 拆出 9 个布尔，然后：

| 控件 | 怎么设 |
|---|---|
| `SkillBar` | `Set Visibility`，`InVisibility` = **Select**（Index = `AllowSkillBar`，False = `Collapsed`，True = `Visible`） |
| `AttributeChange` | 同上，Index = `AllowAttributeChange` |
| `QuestTracker` | 同上，Index = `AllowQuestTracker` |
| `BossBar` | `Branch`（Condition = `AllowBossBar`）→ false: `Set Visibility(Collapsed)`；true: **什么都不做** |
| `LevelBar` / `Inventory` / `QuestResult` / `StatsPanel` / `PauseMenu` | 直接 `Set Visibility(Collapsed)`，不用 Select（默认关闭、靠按键打开） |

**Select 的正确接法（关键）**

1. 先建 `SkillBar → Set Visibility` 节点，`InVisibility` **先别连**。
2. 新建空 `Select` 节点，把它的 `Return Value` 拖到 `Set Visibility` 的 `InVisibility` 上——Select 会自动变成 `ESlateVisibility` 类型，两个 Option 变成下拉框。
3. `Option 0`（False）下拉选 **`Collapsed`**，`Option 1`（True）下拉选 **`Visible`**。
4. `Index` 接 `Break` 出来的 `AllowSkillBar`。
5. **Option 0 / Option 1 上不要接任何线**。特别不要接「变量赋值节点（`W_SkillBar.Visibility = …`）的 `Output_Get`」——那个引脚读的是控件**当前**的可见性，不是常量；而赋值节点已经把当前值改过了，两个 Option 会读到同一个值，Select 等于失效。

> **Select 不是从 `Policy` 引出的。** `Policy` 只负责被 `Break` 拆成 9 个布尔；Select 的 `Index` 接的是**那一个**布尔，两个 Option 里放的是**可见性枚举**（`Collapsed` / `Visible`），不是结构体。Option 里出现结构体＝接错了。

**第 2 步的 exec 链（全部串在 `SET Policy.then` 后面）**

```
SET Policy.then
 → SkillBar.SetVisibility
 → AttributeChange.SetVisibility
 → QuestTracker.SetVisibility
 → Branch(AllowBossBar)  ├ false → BossBar.SetVisibility(Collapsed)
                         └ true  → （空）
 → LevelBar.SetVisibility(Collapsed)
 → Inventory.SetVisibility(Collapsed)
 → QuestResult.SetVisibility(Collapsed)
 → StatsPanel.SetVisibility(Collapsed)
 → PauseMenu.SetVisibility(Collapsed)
```

细节：

- **`Get Current Level Name` 的 `Remove Prefix` 必须勾上**，否则 PIE 下拿到的是 `UEDPIE_0_WarriorMap`，查表查不到。
- `Get Data Table Row` 是纯节点；`Out Row` 直接连 `SET Policy`。查不到行时 `Out Row` 返回全默认值，正好是“全隐藏”。
- **LevelBar**：这张图允许时也先保持 `Collapsed`（因为默认要隐藏，等玩家按 P）。所以它的可见性这一行直接写 `Set Visibility(Collapsed)` 就行，`AllowLevelBar` 只用来给按键判断。
- **BossBar**：允许时**不要**强行设 `Visible`（没 Boss 时会挂一条空血条）。逻辑是：`Branch(Policy.AllowBossBar)` → false 时 `Set Visibility(Collapsed)`；true 时什么都不做，交给 `W_BossHealthBar` 自己的“附近有 Boss 才显示”。
- **Inventory / QuestResult / StatsPanel / PauseMenu** 一律先 `Collapsed`，等按键或事件再打开（每次换图都从关闭状态开始，避免上一张图开着背包带过来）。

### 2.3 四个开关函数（都先查 `Policy`，不允许就直接 `Return`）

`ToggleStats`（已有，按 B）：

```
ToggleStats
  Branch（Condition = Policy.AllowStatsPanel）
    ├ false → （直接结束，不弹）
    └ true  → StatsPanel → Is Visible → Branch
                ├ true  → Set Visibility(Collapsed)
                └ false → Set Visibility(Visible) → StatsPanel.RefreshIdentity
```

`ToggleInventory`（新建，按 O）——照 `ToggleStats` 复制，控件换 `Inventory`，把 `RefreshIdentity` 那句删掉：

```
ToggleInventory
  Branch（Policy.AllowInventory）
    ├ false → 结束
    └ true  → Inventory → Is Visible → Branch
                ├ true  → Collapsed
                └ false → Visible
```

`ToggleLevelBar`（新建，按 P）——同上，控件换 `LevelBar`：

```
ToggleLevelBar
  Branch（Policy.AllowLevelBar）
    ├ false → 结束
    └ true  → LevelBar → Is Visible → Branch
                ├ true  → Collapsed
                └ false → Visible → LevelBar 刷新一次（看 6.1）
```

`ShowPauseMenu`（已有，按 M）——最前面加一道门：

```
ShowPauseMenu
  Branch（Policy.AllowPauseMenu）
    ├ false → 结束
    └ true  → PauseMenu.SetVisibility(Visible)（后面原来那句）
```

`HidePauseMenu` **不用**加门（关闭永远允许）。

### 2.4 `ToggleAttributeChange` 怎么办

按新规则，`AttributeChange` 是“战斗图里全程显示”，不再按键开关。所以 `ToggleAttributeChange` 函数和 `IA_AttributeChanges` 绑定都**用不上了**：

- 函数可以留着不删（无害），也可以删；
- `Player_PC` 里 `IA_AttributeChanges Triggered → ...` 那条链删掉。

---

## 3. 改 `Player_PC`

### 3.1 `EnsureHUD`（照旧）

```
IsValid（HUDWidget）
   ↓
Branch
   ├ False → Create Widget（Class = W_HUD，OwningPlayer = Get Player Controller）
   │          → SET HUDWidget = Return Value
   │          → Add to Viewport（ZOrder = 0）
   │          → 接 Return
   └ True  → 接同一个 Return
```

### 3.2 五个阶段分支（`FlowGate_ApplyStage`）

```
Switch on EMyFlowStage
  Register        → Create Widget(W_Register) → AddToViewport(10) → 鼠标true → UI Only
  Experience      → EnsureHUD → HUDWidget.ApplyMapPolicy → Game Only → 鼠标false
  FormalAwakening → EnsureHUD → HUDWidget.ApplyMapPolicy → Game Only → 鼠标false
  QuestRunning    → EnsureHUD → HUDWidget.ApplyMapPolicy → Game Only → 鼠标false
  Academy         → EnsureHUD → HUDWidget.ApplyMapPolicy
                   → Create Widget(W_AcademyTeaser) → AddToViewport(10)
                   → 鼠标true → SetInputMode_GameAndUIEx（InWidgetToFocus = Teaser）
```

- **注册分支不建 HUD**，`Create Widget(W_HUD)`、`SET HUDWidget`、`Set Visibility` 那一串旧节点全删（注册图里一个 UI 都不该有）。
- 其余四支走 `EnsureHUD`，跨关卡自动补建、同关卡反复切阶段不叠加。
- `ApplyMapPolicy` 只在这里调；它顺便把所有“默认折叠”的控件收起来。
- 学府图按你原来的接法保留 `W_AcademyTeaser`（它不归 `W_HUD` 管），但**必须仍然建 HUD**——策略表里学府允许 `O/B/P/M`，没 HUD 就按了没反应。
- 学府的输入模式用 **`GameAndUI`**，不要用 `UI Only`：`UI Only` 会把 Enhanced Input 全部吞掉，`O/B/P/M` 这几个键就废了。`GameAndUI` 下鼠标能点 Teaser 按钮，快捷键也还能用。

### 3.3 按键绑定（`Player_PC` 的输入事件）

| 按键 | 输入动作 | 链 |
|---|---|---|
| **B** | `IA_Stats` | `IsValid(HUDWidget)` → `HUDWidget.ToggleStats` |
| **O** | 新建 `IA_Inventory` | `IsValid(HUDWidget)` → `HUDWidget.ToggleInventory` |
| **P** | 新建 `IA_LevelBar` | `IsValid(HUDWidget)` → `HUDWidget.ToggleLevelBar` |
| **M** | `IA_Menu` → 现有 `TogglePause` | 不变（门在 `ShowPauseMenu` 里） |
| ~~A~~ | `IA_AttributeChanges` | 整条删掉（属性变化面板改由 `ApplyMapPolicy` 控制） |
| ~~C~~ | — | 原来的 C 键改成 B 键 |

> 现在 `HUDWidget` 为空时按 B/O/P 什么都不做（注册图没 HUD）。

### 3.4 本轮不动的部分

- `W_AddressChange` 以外的面板内容逻辑（`RefreshIdentity`、`W_QuestResult` 按钮）都不用改。
- `W_BossHealthBar` 自己的“有 Boss 才显示”逻辑不用改。

---

## 4. 输入资产要补的东西

1. **新建 2 个输入动作**：`Content/BP_Player/增强输入/IA_Inventory`、`IA_LevelBar`（类型都是 Digital (bool)）。
2. 打开 `Content/BP_Player/增强输入/基础`（你的 IMC），把这 2 个动作加进去，绑 `O` / `P`。
3. `IA_Stats` 的键从 `C` 改成 **`B`**；`IA_Menu` 的键从 `Esc` 改成 **`M`**。
4. 确认 `BP_PlayerBase` 的 `MappingContext` 指向「基础」而不是 `IMC_Default`（否则以上按键全无反应）。

---

## 5. 验收清单（按关卡过）

1. **LoginScreenMap**：屏幕上只有 `W_Register`；B/O/P/M 全部无反应（连 HUD 都没建）。
2. **AwakingMap**：进图后屏幕干净——没有等级条、没有技能栏、没有 Boss 血条；按 `B` 弹属性面板、按 `M` 弹暂停菜单；按 `O` / `P` 无反应。
3. **WarriorMap / MageMap / BeasTamerMap**：
   - 技能栏、属性变化面板**一进图就在**；
   - 等级条默认**不显示**，按 `P` 出现，再按 `P` 收起；
   - Boss 出现时 Boss 血条出现，Boss 死后消失；
   - `O` 无反应（背包在战斗图不开放）。
4. **OfficialAwakeningMap**：没有技能栏、没有 Boss 血条、没有属性变化面板；`O` 能开背包、`B` 属性、`M` 暂停、`P` 等级条。
5. **CollectQuestMap**：任务追踪面板出现（因为接任务后进这张图）；`O` 背包、`B`、`M`、`P` 正常；任务成败 → `W_QuestResult` 弹出，点「进入学府」后进 `AcademyMap`。
6. **AcademyMap**：任务追踪消失；`O` / `B` / `M` / `P` 正常；`W_AcademyTeaser` 显示。
7. **换图回归**：从战斗图带着“背包开着”切到 `OfficialAwakeningMap`，背包应该是关的（`ApplyMapPolicy` 会收起来）。
8. **未知关卡**（比如 `NewWorld`）：所有 HUD 控件都不出现（查不到表行＝全 false）。

---

## 6. 常见卡点

1. **`Get Current Level Name` 没勾 Remove Prefix**：PIE 下拿到 `UEDPIE_0_XxxMap`，所有行都查不到 → 全图无 UI。这是最容易踩的一条。
2. **数据表行名大小写对不上**：`OfficialAwakeningMap` 必须和 `.umap` 文件名一模一样。
3. **`EnsureHUD` 里忘了 `ApplyMapPolicy`**：控件会停留在设计器里的默认可见性（比如技能栏一直显示）。补一句即可。
4. **`Set Visibility` 不会重跑 `Construct`**：等级条/技能栏里的数字如果是在 `Construct` 里初始化的，从折叠变显示后不会刷新。需要的话在 `ToggleLevelBar` 的 true 分支里调一次刷新（跟 `ToggleStats` 调 `RefreshIdentity` 一个道理）。
5. **`BossBar` 被强行设成 `Visible`**：会挂一条空血条在没 Boss 的图上。记住“允许 ≠ 显示”，允许时交给它自己判断。
6. **PauseMenu 与游戏暂停联动**：`ShowPauseMenu` 只负责显示图，`Set Game Paused` / 鼠标 / 输入模式仍然在 `Player_PC.TogglePause` 里，别搬进 HUD。
7. **改了 `ApplyMapPolicy` 的时机**：如果发现换图后策略没生效，检查该图的 `FlowGate_OnLevelStart` 是否真的调了 `FlowGate_ApplyStage`。
