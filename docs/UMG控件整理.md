# UMG 控件整理（审计报告 + 待办）

> 这份文档是**静态扫描**出来的结果：把 `Content` 下所有 `.uasset` 的字符串名表扒了一遍，看"谁引用了谁"。
> **能看出来的**：某个控件有没有内容、有没有被别人引用、绑了哪些输入动作。
> **看不出来的**：蓝图里具体的**连线关系**、IMC 里**哪个键对应哪个动作** —— 这两件事要你在编辑器里点开确认（文末有清单）。
>
> 扫描时间：2026-10-20

---

## 一、先看结论（三句话）

1. **按 Tab 没反应**，是因为 `W_AttributeChange` 做完了但**没人创建它** —— 工程里没有任何地方 `CreateWidget` + `AddToViewport` 它。
2. **UI 逻辑现在有两套在跑**：`Player_PC` 和 `BP_PlayerBase` 都在创建 / 开关同一批控件（`W_StatsPanel`、`W_PlayerManuWidget`）。跟"两套键位不能并存"是同一类坑，建议只留一套。
3. **废稿有 2 个**（`W_Thakyou`、`Content/UMG/_Backup/`），**重复输入动作有 1 组**（`IA_Stats` / `IA_PlayerStatsPanel`）。

---

## 二、UMG 资产清单

目录：`Content/UMG/`

| 控件 | 体量 | 有无实质内容 | 用途 / 可疑点 |
|---|---|---|---|
| `W_AttributeChange` | 129KB | ✅ 完整 | CanvasPanel + ProgressBar + TextBlock；函数 `GetHealthPercent` / `GetManaPercent` / `GetAttack` / `GetDefense`；委托 `OnMyAttributeChanged` + `HandleAttributeChanged`；引用 `BP_PlayerBase`。**做法正确**（走"属性变化委托 + 统一刷新"），纯粹没被创建 |
| `W_StatsPanel` | 266KB | ✅ 完整 | VerticalBox + TextBlock + Image；读 GameInstance / `ST_Class`（觉醒信息）+ 属性数值；引用 `BP_PlayerBase`。符合既有规范 |
| `W_AwakeWidget` | — | ✅ 完整 | 觉醒界面：Border / VerticalBox / HorizontalBox / Image；TextBlock_HP / MP / ATK / DEF / Talent；读 GameInstance、读 `DT_Talent` |
| `W_PlayerClass` | — | ✅ 完整 | 3 个按钮（Warrior / Elementalist / Beasttamer）+ 职业立绘；已接 `OpenLevelBySoftObjectPtr` |
| `W_PlayerManuWidget` | 418KB（最大） | ✅ 完整 | 约 10 个按钮：Resume / Save / Load / Quit / Audio / Graphics / KeyBind …；含 CheckBox、ComboBoxString、`SetVisibility`；引用 `W_Setting`、`W_KeyBindRow`、`DT_KeyBind`、`Player_PC`。**就是"暂停页面"本体** |
| `W_Setting` | — | ✅ 完整 | ScrollBox + Image + TextBlock；引用 `W_KeyMappingInfo` |
| `W_KeyMappingInfo` | — | ✅ 完整 | Button_Reset + TextBlock；被 `W_Setting` 引用 |
| `W_KeyBindRow` | — | ✅ 完整 | Button_Key + TextBlock；引用 `ST_KeyBindConfig`。按键行 |
| `W_Thakyou` | 32KB（极小） | ⚠️ **废稿** | 只有 Image_38 + TextBlock；**没有任何资产引用它** |
| `_Backup\W_AwakeWidget_20261008_before_construct_fix` | — | ⚠️ **备份稿** | `W_AwakeWidget` 的旧副本，还留在 Content 里（会被打包进游戏） |

---

## 三、核心问题一：Tab 按了没反应

### 现象
按下 Tab，属性变化面板不出来。

### 原因（已查实）
- Tab 在 IMC `基础` 里**有绑定**，动作 `IA_AttributeChanges` 也确实存在于该 IMC 的动作列表里 → **输入事件是触发的**；
- 但全工程扫下来，`W_AttributeChange` 这个名字**只出现在它自己文件里**，其它资产（包括 `Player_PC`、`BP_PlayerBase`、`BP_Awaking`）**都没引用它**；
- 也就是说：**没有任何地方 `Create Widget(W_AttributeChange)` → `Add To Viewport`**，控件永远不会上屏。

一句话：**控件做好了，没插上去。**

### 修法（在 `Player_PC` 里补，照抄已有写法即可）
1. 打开 `Player_PC`；
2. 找到 `IA_AttributeChanges` 的输入事件节点（如果没有，先去 IMC 确认 Tab 到底绑的是哪个动作）；
3. 照抄它现在处理 `IA_Stats` 的那段：
   ```
   按下 → Create Widget (Class = W_AttributeChange, Owning Player = Self)
        → Add To Viewport
   再按下 → Remove From Parent（或 Set Visibility = Collapsed）
   ```
4. 里面若涉及暂停 / 输入模式，跟 `IA_Stats` 那段保持一致（`Set Input Mode Game And UI` / `Game Only` 成对出现，别漏）。
5. 编译 → 保存 → PIE 按 Tab 验收。

---

## 四、核心问题二：UI 逻辑有两套在跑

| 资产 | 绑定的输入动作 | 创建 / 操作的控件 |
|---|---|---|
| `Player_PC` | `IA_Stats`、`IA_Menu` | `W_StatsPanel`、`W_PlayerManuWidget` |
| `BP_PlayerBase` | `IA_AttributeChanges`、`IA_PlayerStatsPanel`、`IA_Menu` | `W_StatsPanel`、`W_PlayerManuWidget` |

**两边管同一批控件** → 按下某个键可能同时被两处响应，出现"关了又开 / 开了又关"、输入模式互相抢占。

> 这条和你们之前的教训是同一类：**两套实现不可并存**（键位那次是"两套键位配置互相覆盖"，这次是"两套 UI 创建逻辑互相打架"）。

### 建议
把 UI 的**键位响应 + 控件创建**统一收到 **`Player_PC`**：
- 理由：控制器本来就负责 UI、输入模式、暂停，Pawn 应该只管战斗技能（GAS）。
- 动作：把 `BP_PlayerBase` 里所有"创建控件 / 开关键位"的节点删掉，只留 `Player_PC` 一套。
- 删之前先把 `Player_PC` 那套补全（尤其是 Tab 那段），确认三个键都能用，再回头清 `BP_PlayerBase`。

---

## 五、三个键的落位（你的需求 vs 现状）

| 键 | 你要的效果 | 现状 | 待办 |
|---|---|---|---|
| **B** | `W_StatsPanel`：觉醒情况 + 选职业后属性（血/蓝随战斗变化） | 控件已做；`Player_PC` 绑的是 `IA_Stats`，按下会创建它 ✅ | **在 IMC `基础` 里确认 `IA_Stats` 绑的是 B 键**（我扫到 IMC 里有 `Tab`、`LeftMouseButton`，没扫到 `B`，可能压根没绑） |
| **Tab** | `W_AttributeChange`：血 / 蓝 / 攻击 / 防御实时变化 | IMC 里有 `IA_AttributeChanges`，但**没人创建该控件** ❌ | 按"第三节"的修法补上创建逻辑 |
| **M** | 暂停页：保存 / 读取 / 音量 / 屏幕大小 / 返回 / 返回关卡 / 退出 | `IA_Menu` 与 `W_PlayerManuWidget` 都存在，菜单里已有 Resume / Save / Load / Quit / Audio / Graphics / KeyBind ✅ | ① 确认 IMC 里 `IA_Menu` 绑的是 M 键；② 确认菜单里**"返回关卡"和"返回（主菜单）"两个按钮都在**（静态看只有上面那几个，疑似缺"返回关卡"） |

> **注意**：B 面板和 Tab 面板功能上有重叠（都要显示血/蓝）。建议在文档/命名上就明确分工：
> - `W_StatsPanel`（B）= **静态信息**：觉醒天赋 + 职业 + 基础属性构成；
> - `W_AttributeChange`（Tab）= **实时数值**：战斗中血/蓝/攻/防的当前值。
> 别让两个面板显示同一批数字，否则以后改数值要改两处。

---

## 六、废稿 / 重复稿清单与清理动作

### 清理原则
**先移出 `Content`，不要直接删** —— 移到工程外的 `_Backup` 目录（符合"多备份"习惯；放在 Content 里会被打进包体）。

| 对象 | 类型 | 判断理由 | 建议 |
|---|---|---|---|
| `Content/UMG/W_Thakyou` | 废稿 | 只有 Image + TextBlock，无任何资产引用 | 若确实是准备用的"结算界面"，就留着并告诉我；否则移到 `_Backup` |
| `Content/UMG/_Backup/W_AwakeWidget_20261008_before_construct_fix` | 备份稿 | `W_AwakeWidget` 的旧副本 | 整个 `Content/UMG/_Backup/` 移到工程外 |
| `IA_PlayerStatsPanel` | 重复 | 与 `IA_Stats` 功能重复 | 二选一保留：**保留 `IA_Stats`（给 B）**，废掉 `IA_PlayerStatsPanel`，连同它在 `BP_PlayerBase` 里的绑定一起删 |
| `IA_AttributeChanges` | 保留但需理清 | 与 `W_AttributeChange` 撞名/撞功能，但它是 Tab 的入口 | **保留**，用它开 `W_AttributeChange` |

### 保留建议（最终应为 3 个入口动作）

| 键 | InputAction | 打开的控件 |
|---|---|---|
| B | `IA_Stats` | `W_StatsPanel` |
| Tab | `IA_AttributeChanges` | `W_AttributeChange` |
| M | `IA_Menu` | `W_PlayerManuWidget`（暂停页） |

---

## 七、需要你在编辑器里人工核对的清单

静态扫描看不到"连线"和"键位对应关系"，下面这些必须在编辑器里看一眼：

- [ ] 打开 `Content/BP_Player/增强输入/基础.uasset`（这是 IMC），确认：
  - [ ] `Tab` 那一行的 Action 是不是 `IA_AttributeChanges`
  - [ ] `B` 键有没有绑定（对应哪个 Action）
  - [ ] `M` 键有没有绑定（对应哪个 Action）
- [ ] 打开 `Player_PC`，确认：
  - [ ] `IA_Stats` 事件里创建的确实是 `W_StatsPanel`，且**按下/再按**是一开一关
  - [ ] `IA_Menu` 事件里创建的是 `W_PlayerManuWidget`，且**暂停**（`Set Game Paused`）成对出现
  - [ ] `IA_AttributeChanges` 事件是否存在（不存在就补，见第三节）
- [ ] 打开 `BP_PlayerBase`，确认里面那套 UI 创建节点是否已被 `Player_PC` 覆盖（重复的话删掉，见第四节）
- [ ] 打开 `W_PlayerManuWidget`，确认暂停页按钮是否齐全：
  - [ ] 保存 / 读取
  - [ ] 音量大小
  - [ ] 屏幕大小（分辨率/画质）
  - [ ] 返回
  - [ ] **返回关卡** ← 疑似缺
  - [ ] 退出

---

## 八、修复顺序（建议照这个顺序做）

1. 先在 `Player_PC` 里把 **Tab → `W_AttributeChange`** 补上（本次最直接的诉求）；
2. 再去 IMC `基础` 核对 **B / M 键**是否绑到了 `IA_Stats` / `IA_Menu`，缺的补上；
3. 核对 `W_PlayerManuWidget` 的按钮是否齐全（补"返回关卡"）；
4. 确认三个键都能用之后，**再回头清理** `BP_PlayerBase` 里那套重复的 UI 逻辑；
5. 最后处理废稿：`W_Thakyou`、`Content/UMG/_Backup/`、`IA_PlayerStatsPanel`，移到工程外 `_Backup`。

> 第 4 步一定要放在第 1~3 步之后 —— 先删旧的，中间那段时间你会没有可用的 UI，容易误判成"又坏了"。

---

## 附：本次是怎么查的（以后你自己也能复查）

这些 `.uasset` 是二进制文件，**用普通文本搜索（Grep）会直接跳过、误报"没有匹配"**。要这样查：

```powershell
# 把一个 uasset 的字节转成可见字符串，再筛选关键词
$f = 'c:\UE_Projects\My_Awaking_Game\Content\UMG\W_AttributeChange.uasset'
$b = [IO.File]::ReadAllBytes($f)
$s = -join ($b | %{ if($_ -ge 32 -and $_ -le 126){[char]$_} else {"`n"} })
$s -split "`n" | ?{ $_.Length -ge 4 } | Select-Object -Unique |
    Select-String -Pattern 'CreateWidget|AddToViewport|GetHealth|ProgressBar'
```

```powershell
# 批量查"谁引用了某个名字"（比如谁创建了 W_AttributeChange）
$dirs = @('c:\UE_Projects\My_Awaking_Game\Content\UMG',
          'c:\UE_Projects\My_Awaking_Game\Content\BP',
          'c:\UE_Projects\My_Awaking_Game\Content\BP_Player\GamePlay')
foreach($d in $dirs){
  Get-ChildItem $d -Recurse -Filter *.uasset | %{
    $b=[IO.File]::ReadAllBytes($_.FullName)
    $s=-join ($b | %{ if($_ -ge 32 -and $_ -le 126){[char]$_} else {"`n"} })
    if($s -match 'W_AttributeChange'){ Write-Output $_.FullName }
  }
}
```

> 注意：**任何资产都会包含自己的名字**，所以"命中自己"不算引用。判断"有没有被别人引用"时要排除它自己。
