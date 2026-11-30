# W_HUD 总装与补全：接线步骤

> 目标：让 `W_HUD` 成为**唯一的游戏内 UI 容器**。
> `Player_PC` 只负责“按键 + 暂停状态 + 输入模式”，不再自己 `Create Widget`。
>
> 读法：第 1 节是现状，第 2 节是最终结构，第 3~7 节是照着做的步骤，第 8 节是验收。

---

## 0. 一句话结论

`W_HUD` 现在**已经装了 9 个子控件**，缺的不是控件，而是：

1. 设计器里的层级 / 命名 / 默认可见性要统一；
2. 缺 3 个“开关函数”（`ToggleStats`、`ShowPauseMenu`、`HidePauseMenu`）；
3. `Player_PC` 里那 4 个 `Create Widget` 要删掉，改成调上面这些函数。

`W_Setting` **暂时不用塞进 HUD**——它和 `W_PauseMenu` 的“按键/画质/音频”页功能重叠，取舍见第 9 节。

---

## 1. 现状盘点（从 uasset 里读到的）

`Content/UMG/PlayerUI/AllUI/W_HUD.uasset`（39 KB，10/31 16:55 保存）当前引用到的**子控件类**：

| 子控件类 | 是否已挂 | 默认该怎么用 |
|---|---|---|
| `W_LevelBar` | ✅ | 常驻（等级条） |
| `W_SkillBar` | ✅ | 常驻（技能栏） |
| `W_BossHealthBar` | ✅ | 常驻（Boss 战才由自己显示） |
| `W_QuestTracker` | ✅ | 常驻（右侧任务追踪） |
| `W_QuestResult` | ✅ | 默认折叠，任务结束弹 |
| `W_Inventory` | ✅ | 默认折叠 |
| `W_StatsPanel` | ✅ | 默认折叠，按 C 开 |
| `W_AttributeChange` | ✅ | 默认折叠，按 A 开 |
| `W_PauseMenu` | ✅ | 默认折叠，按 Esc 开 |
| `W_Setting` | ❌ 没有（`W_Setting_C` 不在包里） | 见第 9 节 |
| `W_ExpPopup` | ❌ 不需要（飘字由 `W_LevelBar` 临时 `Create`） | — |

同时 `Player_PC` 里还有**第二份**：

- `Create Widget(W_StatsPanel)`（按 C）
- `Create Widget(W_PauseMenu)`（按 Esc，旧名字 `W_PlayerManuWidget` 已改名）
- `Create Widget(W_AttributeChange)`（按 A）
- 以及两个**悬空孤岛**：`Create Widget(W_SkillBar)`、`Create Widget(W_BossHealthBar)`（执行入口已断，不会跑，但节点还在）

这些就是“屏幕上一份、背后一份”的来源，全部要清掉。

---

## 2. 最终结构（照这个摆）

```
W_HUD  (根控件 = CanvasPanel，Visibility = Self Hit Test Invisible)
│
├── LevelBar          W_LevelBar          Visible     顶部或左下
├── SkillBar          W_SkillBar          Visible     底部居中
├── BossBar           W_BossHealthBar     Visible     顶部居中
├── QuestTracker      W_QuestTracker      Visible     右侧
├── QuestResult       W_QuestResult       Collapsed   （任务结果弹窗）
├── Inventory         W_Inventory         Collapsed   （背包，暂时没键位）
├── StatsPanel        W_StatsPanel        Collapsed   （按 C）
├── AttributeChange   W_AttributeChange   Collapsed   （按 A）
└── PauseMenu         W_PauseMenu         Collapsed   （按 Esc，ZOrder 100，放最后）
```

三条硬规则：

1. **常驻类**（LevelBar / SkillBar / BossBar / QuestTracker）的 `Visibility` 设 `Self Hit Test Invisible`——能看见但不挡鼠标，否则打怪点不动。
2. **折叠类**默认 `Collapsed`；打开时由函数改成 `Visible`。
3. `PauseMenu` **放在 Canvas 的最后**（或 `Canvas Panel Slot → ZOrder = 100`），保证它是盖在最上面的那层。

> 为什么要“折叠 + 显示”，不“创建 + 销毁”：
> 控件一直在，`Construct` 只跑一次，委托（`OnLevelChanged` 之类）只绑一次，不会出现“绑两次、刷两次”的老问题。代价是：**显示的时候数据不会自动刷新**，所以 `StatsPanel` 打开前要手动调一次 `RefreshIdentity`（第 4 节写了）。

---

## 3. 第一步：设计器整理（8 小步）

1. 打开 `W_HUD`。
2. 确认根是 `Canvas Panel`，在「细节 → 渲染 → 可见性」里选 `Self Hit Test Invisible`。
3. 逐个选中 9 个子控件，在细节面板勾上 **`Is Variable`**（不勾后面函数里就拖不出来）。
4. 变量名统一成下表（如果你现在叫 `W_LevelBar`、`W_SkillBar` 这种也可以，全文按你实际的写就行）：

| 控件 | 建议变量名 |
|---|---|
| W_LevelBar | `LevelBar` |
| W_SkillBar | `SkillBar` |
| W_BossHealthBar | `BossBar` |
| W_QuestTracker | `QuestTracker` |
| W_QuestResult | `QuestResult` |
| W_Inventory | `Inventory` |
| W_StatsPanel | `StatsPanel` |
| W_AttributeChange | `AttributeChange` |
| W_PauseMenu | `PauseMenu` |

5. 把 `QuestResult` / `Inventory` / `StatsPanel` / `AttributeChange` / `PauseMenu` 的可见性都设成 **`Collapsed`**。
6. 常驻四个（LevelBar / SkillBar / BossBar / QuestTracker）设 **`Self Hit Test Invisible`**。
7. 把 `PauseMenu` 拖到子控件列表的最后（或选中它的 Canvas Slot，`ZOrder` 填 100）。
8. `PauseMenu` 内部建议加**一张铺满全屏的半透明黑底 Image**（`Visibility = Visible`），作用有两个：压暗背景、挡住下面的点击穿透。

> 如果 `PauseMenu` 铺满全屏，`ShowPauseMenu` 里不用再单独做遮罩。

---

## 4. 第二步：函数 `ToggleStats`（属性面板开关）

这是 `W_HUD` 里的**函数**（不是事件）。

1. 左侧「我的蓝图 → 函数」新建 `ToggleStats`（无输入、无输出）。
2. 拖出 `StatsPanel` 变量节点。
3. 从它拖出 **`Is Visible`**（UMG 的纯函数，中文「是否可见」）→ 接 `Branch` 的 `Condition`。
4. `Branch` 的 **true**（当前可见 → 要关）：
   `StatsPanel` → `Set Visibility`，枚举选 **`Collapsed`**。
5. `Branch` 的 **false**（当前折叠 → 要开）：
   `StatsPanel` → `Set Visibility`（`Visible`）→ 再调 `StatsPanel` → **`RefreshIdentity`**。
   - `RefreshIdentity` 是你在 `W_StatsPanel` 里建的那个自定义函数，从 `StatsPanel` 引脚拖出才搜得到。
   - **顺序不能反**：先显示、再刷新，这样刷新时布局已经生效。
6. 编译。

节点长相：

```
ToggleStats
  StatsPanel ── Is Visible ──▶ Branch
                                ├ true  → StatsPanel.SetVisibility(Collapsed)
                                └ false → StatsPanel.SetVisibility(Visible)
                                        → StatsPanel.RefreshIdentity
```

> 以后要加“打开属性面板时暂停游戏”，只改这一个函数，不用动按键。

---

## 5. 第三步：函数 `ToggleAttributeChange`（属性变化面板开关）

跟上面一模一样，只是控件换成 `AttributeChange`，**不用**调刷新（它自己 `Construct` 里会刷）。

```
ToggleAttributeChange
  AttributeChange ── Is Visible ──▶ Branch
                                     ├ true  → SetVisibility(Collapsed)
                                     └ false → SetVisibility(Visible)
```

---

## 6. 第四步：函数 `ShowPauseMenu` / `HidePauseMenu`

### 6.1 `ShowPauseMenu`

1. 新建函数 `ShowPauseMenu`。
2. `PauseMenu` → `Set Visibility`（`Visible`）。
3. 可选补一句：`PauseMenu` → `Set Keyboard Focus`（让手柄/键盘能直接操作菜单）。

```
ShowPauseMenu
  PauseMenu.SetVisibility(Visible)
```

> 暂停的“状态”（`Set Game Paused(true)`、鼠标、输入模式）**不在这里做**，留在 `Player_PC`（第 7 节）。这里只负责“把那张图显示出来”。

### 6.2 `HidePauseMenu`

```
HidePauseMenu
  PauseMenu.SetVisibility(Collapsed)
```

### 6.3 （预留，现在不做）`ToggleInventory`

背包还没有键位（项目里没有 `IA_Inventory`）。等加键位时，照 `ToggleStats` 复制一份改成 `Inventory` 就行。函数名先占位即可。

---

## 7. 第五步：`Player_PC` 配合改动

### 7.1 加一个变量

`HUDWidget`：类型 `W_HUD`（Object Reference），「Instance Editable」不勾。

### 7.2 `FlowGate_ApplyStage` 里存一下

在「体验 / 正式觉醒 / 任务中」那条共用的链上：

```
Create Widget(W_HUD)
  → SET HUDWidget = 返回值
  → Add to Viewport
```

原来的 `Create Widget → Add to Viewport` 中间**插一个 SET** 就行，不用重排。

### 7.3 C 键（`IA_Stats`）改成调函数

现在是：`Branch(bStatsOpen) → 建/删 W_StatsPanel`。
改成：

```
IA_Stats Triggered
  → IsValid(HUDWidget)
  → Branch
       ├ true  → HUDWidget → ToggleStats
       └ false → （空，注册/敬请期待阶段没有 HUD）
```

`bStatsOpen` 和 `StatsWidget` 这两个变量就**没用了**，可以删（或留着不接）。

### 7.4 A 键（`IA_AttributeChanges`）同样改

```
IA_AttributeChanges Triggered
  → IsValid(HUDWidget) → Branch
       ├ true  → HUDWidget → ToggleAttributeChange
       └ false → （空）
```

删掉 `Create Widget(W_AttributeChange)` 那条以及变量 `W_AttributeChange`、`bttributeChangeOpen`。

### 7.5 Esc（`TogglePause`）只保留状态，界面交给 HUD

```
TogglePause
  Branch(bGamePaused)
   ├ false（当前没暂停 → 开菜单）
   │   → IsValid(HUDWidget)
   │   → Branch
   │        ├ true → HUDWidget → ShowPauseMenu
   │        │       → Set Game Paused(true)
   │        │       → SET bShowMouseCursor = true
   │        │       → Set Input Mode Game And UI Ex(PlayerController, HUDWidget, DoNotLock, false)
   │        │       → SET bGamePaused = true
   │        └ false → （空）
   │
   └ true（已暂停 → 继续）
       → ResumeGame（你现有的那条链）
```

`ResumeGame` 链的**第一步**加一句：`HUDWidget → HidePauseMenu`，然后照旧
`SET bGamePaused=false → RemoveFromParent(旧的 PauseWidget) → 清变量 → SetInputMode_GameOnly → Set Game Paused(false)`。

> 把 `RemoveFromParent(PauseWidget)` 那一步删掉，换成 `HidePauseMenu`。
> 变量 `PauseWidget` 也就没用了。

### 7.6 要删的节点清单

| 删什么 | 在哪 |
|---|---|
| `Create Widget(W_StatsPanel)` 整条（含 AddToViewport / SET StatsWidget） | C 键分支 |
| `Create Widget(W_PauseMenu)` 整条（含 SetGamePaused、鼠标、SET PauseWidget） | TogglePause 的 false 分支 |
| `Create Widget(W_AttributeChange)` 整条 | A 键分支 |
| `Create Widget(W_SkillBar)` + `SET SkillBarWidget` + `AddToViewport` | `ShowSkillBar` 后面的孤岛 |
| `Create Widget(W_BossHealthBar)` + `SET WB_BossHealthBar` + `AddToViewport` | `Boss HP Bar UI` 后面的孤岛 |
| 变量 `StatsWidget` / `PauseWidget` / `SkillBarWidget` / `WB_BossHealthBar` / `W_AttributeChange` / `bStatsOpen` / `bttributeChangeOpen` | 我的蓝图 → 变量 |

> 孤岛删之前先看一眼：`ShowSkillBar` 和 `Boss HP Bar UI` 这两个自定义事件如果还被别的蓝图 `Call`，**事件本身留着**（现在 `then` 是空的），只删后面的创建链。

---

## 8. W_PauseMenu 里的按钮（如果还没接）

`W_PauseMenu` 现在已经有这些按钮（从资产里读到的）：
`Button_Resume` / `Button_Quit` / `Button_Save` / `Button_Load` / `Button_ReturnAwaken` / `Button_KeyBind` / `Button_Audio` / `Button_Graphics`，以及 `MenuSwitcher`、`Slider_Quality`、`Slider_Audio`、`Check_VSync`、`Combo_Resolution`、`Text_AudioValue`。

分工：

| 按钮 | 连什么 |
|---|---|
| 继续 | `Get Owning Player → Cast<Player_PC> → ResumeGame` |
| 存 / 读档 | 同一个 Cast → `SaveProgress` / `LoadProgress` |
| 退出 | `Quit Game`（`GameplayStatics`，`PlayerController` 接 `Get Owning Player`） |
| 返回觉醒（`Button_ReturnAwaken`） | 切阶段 + 换图，**顺序**：`SET FlowStage=正式觉醒（或觉醒）` → `Open Level` |
| 按键 / 音频 / 画质 | 内部 `MenuSwitcher` 换页，这几个不该调外部 |

> 原则：按钮只管“叫 `Player_PC` 做事”，**不要自己 `Set Game Paused(false)`**。暂停状态只有一个出口（`Player_PC.ResumeGame`），以后加“暂停时不能开背包”“暂停时禁用技能”，只改那一处。

---

## 9. `W_Setting` 到底放不放

现状：
- `W_PauseMenu`（415 KB）里**已经有**音频 / 画质 / 按键三页（`Slider_Audio`、`Slider_Quality`、`Check_VSync`、`Combo_Resolution`、`Button_KeyBind`、`W_KeyBindRow`）。
- `W_Setting`（110 KB）是另一套按键重绑定面板（`GetPlayerMappingRows`、`EnhancedInputUserSettings`）。

三种组合，选一个：

| 方案 | 做法 | 适合 |
|---|---|---|
| **A（推荐）** | 只留 `W_PauseMenu`，`W_Setting` 不用进 HUD | 现在这套已经能跑，改动最少 |
| B | `W_PauseMenu` 只留“继续 / 存读档 / 退出”，设置页删掉；HUD 里再加 `W_Setting` 作为独立“设置面板” | 你想把设置和暂停拆开 |
| C | 两套都留（重复功能） | 不建议，两处都能改键位，以后必出“改了没生效” |

选 A 的话，`W_Setting` 这个资产先留着当素材/备份，别删。

---

## 10. 验收清单

1. **注册阶段**：开局只有注册界面，没有 HUD，按 C/A/Esc 都没反应（正常，那时没 HUD）。
2. **进入 AwakingMap**：只看到 一份等级条、一份技能栏；Boss 血条只有一条。
3. **按 C**：属性面板出现，等级/经验/称号都是最新的；再按 C 消失。
4. **升级**：面板开着时升级，数值变（说明 `OnLevelChanged` 绑上了）。
5. **按 A**：属性变化面板出现/消失。
6. **按 Esc**：菜单弹出、游戏停住、鼠标出现、能点「继续」恢复；再按 Esc 也能恢复。
7. **暂停时**：鼠标能点按钮；**恢复后**鼠标消失、能走路打怪。
8. 全程没有“两个一样的面板叠在一起”。

---

## 11. 以后要加东西，插在哪

| 想加的东西 | 插在哪 |
|---|---|
| 新的常驻 HUD（小地图、连击数） | 设计器加一个子控件 + 变量，默认 `Self Hit Test Invisible` |
| 新的弹层（背包、图鉴） | 设计器加一个子控件，默认 `Collapsed` + 复制一份 `ToggleStats` 改名 |
| 新的键位 | `Player_PC` 加一个 `EnhancedInputAction` → `IsValid(HUDWidget)` → `HUDWidget.xxx()` |
| 暂停时的额外规则 | 只改 `Player_PC.TogglePause` / `ResumeGame` |
| 换一套 HUD 皮肤 | 新建 `W_HUD_Skin2`，`Player_PC` 里只改 `Create Widget` 的那个类 |
