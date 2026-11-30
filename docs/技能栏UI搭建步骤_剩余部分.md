# 技能栏 UI：进度核对 + 剩余步骤（2026-10-24 核对版）

> 配套文档：`技能栏UI搭建步骤.md`（原始总纲，设计思路都在那边）。
> 这份只做两件事：**① 告诉你哪些已经做完、哪些没做；② 把没做的部分写成能照着点的步骤。**

---

## 零、现状核对结果

| 项目 | 结论 | 我核对的依据 |
|---|---|---|
| C++ 查询接口 | ✅ **已完成** | `MyGameplayAbility.h` 有 `Icon / DisplayName / Description`；`MyPlayerBase.h` 和 ASC 上各有一份三个查询函数 |
| 技能格 `W_SkillSlot` | ✅ **已完成** | 资产存在（今天 16:49 保存）；变量 `InputTag / OwnerPlayer / KeyText / Img_Icon / Txt_Key / Img_Cooldown / Txt_Cooldown / Cached*` 全在；函数 `RefreshSlot / RefreshCooldown` 都在；两个派发器 `OnSlotHovered / OnSlotUnhovered` 也在 |
| 技能类填图标/名字/简介 | ❌ **没做** | 9 个 `BP_GA_*` 里**没有一个**引用贴图，也没有 `Icon` 属性值；工程里除了角色贴图外**没有任何图标素材** |
| 技能栏 `W_SkillBar` | ❌ **没建** | `Content/UMG` 下不存在 |
| 提示框 `W_SkillTooltip` | ❌ **没建** | 同上 |
| 挂到屏幕上 | ❌ **没做** | `Player_PC` 里只创建了 `W_StatsPanel / W_AttributeChange / W_BossHealthBar / W_UltimateConfirm / W_PlayerManuWidget`，没有技能栏 |
| 清理 `BP_PlayerBase` 旧 UI 节点 | ❌ **没做** | `BP_PlayerBase` 里还在引用 `W_StatsPanel / W_Setting / W_PlayerManuWidget`，说明旧节点还在 |

**一句话**：地基（C++ 接口 + 单格控件）已经打好了，剩下的是「填数据 → 拼条 → 弹提示 → 挂上屏 → 清残留」。

> 好消息：`W_SkillSlot` 是最难的一块，你已经做完了ww，后面都是拼装活。

---

## 一、准备 9 张图标（先有图，后面才填得进去）

现在工程里一张技能图标都没有，所以这一步必须先做。

### 1.1 建目录、定命名

在 `Content` 下新建文件夹 `Art/SkillIcons`，放这 9 张：

| 文件名 | 用在哪 |
|---|---|
| `T_Icon_Basic` | 普攻（第 1 格） |
| `T_Icon_Shared` | 通用攻击技能（第 2 格） |
| `T_Icon_Ultimate` | 大招（第 4 格） |
| `T_Icon_Talent_Earth` | 土系天赋（第 3 格） |
| `T_Icon_Talent_Fire` | 火系天赋 |
| `T_Icon_Talent_Metal` | 金系天赋 |
| `T_Icon_Talent_Water` | 水系天赋 |
| `T_Icon_Talent_Wood` | 木系天赋 |
| `T_Icon_Talent_Omni` | 全系天赋 |

### 1.2 贴图设置（每张都要一样）

双击贴图 → 右侧细节：

| 属性 | 填什么 | 为什么 |
|---|---|---|
| `Texture Group` | **UI** | 不然 UI 里会糊 |
| `Compression Settings` | **UserInterface2D (RGBA)** | 图标不该被压出色块 |
| `Mip Gen Settings` | `NoMipmaps` | 图标缩放用不上 mip |

> 没有正式美术图时，先用 128×128 的纯色圆/方块占位也行，**关键是路径先占住**，以后换图不用改蓝图。

---

## 二、给 9 个技能填图标 / 名字 / 简介

每个技能蓝图：打开 → 顶部 **类默认值** → 细节面板找 **`MyAbility|UI`** → 填三项 → 编译 + 保存。

| 技能蓝图（父类 C++ 技能基类） | 输入槽 | Icon | Display Name 建议 | Description 建议 |
|---|---|---|---|---|
| `BP_GA_MyBasicAttack` | `Input.Attack` | `T_Icon_Basic` | 普攻 | 挥砍前方敌人，无冷却，低额伤害 |
| `BP_GA_WarriorAttack` | `Input.Skill.Shared` | `T_Icon_Shared` | 裂地斩 | 对近身范围敌人造成伤害，冷却 6 秒 |
| `BP_GA_MageAttack` | `Input.Skill.Shared` | `T_Icon_Shared` | 元素冲击 | 远距离单体伤害，冷却 6 秒 |
| `BP_GA_Talent_Earth` | `Input.Skill.Talent` | `T_Icon_Talent_Earth` | 大地震击 | 范围伤害并减速，冷却 10 秒 |
| `BP_GA_Talent_Fire` | 同上 | `T_Icon_Talent_Fire` | 烈焰灼烧 | 附加持续伤害，冷却 10 秒 |
| `BP_GA_Talent_Metal` | 同上 | `T_Icon_Talent_Metal` | 金锋突刺 | 高倍率单体，冷却 10 秒 |
| `BP_GA_Talent_Water` | 同上 | `T_Icon_Talent_Water` | 寒潮 | 范围伤害，冷却 10 秒 |
| `BP_GA_Talent_Wood` | 同上 | `T_Icon_Talent_Wood` | 荆棘缠绕 | 定身并造成伤害，冷却 10 秒 |
| `BP_GA_Talent_Omni` | 同上 | `T_Icon_Talent_Omni` | 元素归一 | 全属性范围伤害，冷却 10 秒 |
| `BP_GA_Ultimate` | `Input.Skill.Ultimate` | `T_Icon_Ultimate` | 斩杀 | 半血以下清场，需确认是否波及队友 |

> 技能名/简介按你实际数值填，我表里只是占位文案。
> **Icon 是软引用**：直接把贴图拖进那一格就行，存的是路径，不会把贴图塞进内存。
> 天赋 6 个必须**全部**填，因为第 3 格显示哪个取决于你觉醒了谁。

**自检**：随便打开 `BP_GA_Talent_Fire` 的类默认值，`Icon` 那一格不该是 `None`。

---

## 三、建技能栏 `W_SkillBar`

### 3.1 新建

`Content/UMG` → 右键 → User Interface → Widget Blueprint → 命名 **`W_SkillBar`**。

### 3.2 布局（Hierarchy）

```
Canvas Panel (根)
 ├─ Horizontal Box        "HB_Slots"     ← 4 个格子横排
 │    ├─ W_SkillSlot  "Slot_1"
 │    ├─ W_SkillSlot  "Slot_2"
 │    ├─ W_SkillSlot  "Slot_3"
 │    └─ W_SkillSlot  "Slot_4"
 └─ W_SkillTooltip    "Tooltip"           ← 第四步建的，默认 Collapsed
```

摆放建议：`HB_Slots` 锚点拉到**屏幕下方居中**，`Tooltip` 锚点左上，`Visibility = Collapsed`。
`Horizontal Box` 的 `Slot Padding` 给 (0,0,8,0)，格子别黏在一起。

### 3.3 4 个格子的参数（选中子控件 → 右侧细节 → 最上面的可编辑变量）

| 控件 | Input Tag | Key Text |
|---|---|---|
| `Slot_1` | `Input.Attack` | 看你 IMC `基础` 里 `IA_BasicAttack` 绑的键 |
| `Slot_2` | `Input.Skill.Shared` | `IA_Skill01` 绑的键 |
| `Slot_3` | `Input.Skill.Talent` | `IA_Skill02` 绑的键 |
| `Slot_4` | `Input.Skill.Ultimate` | `IA_Ultimate` 绑的键 |

> 键位别照旧文档抄，**打开 `Content/BP_Player/增强输入/基础` 看一眼真实映射**再填。
> 以后接了自定义键位系统，这里可以改成自动读，现在手填最快。

### 3.4 变量（W_SkillBar 自己的）

| 变量名 | 类型 | 用途 |
|---|---|---|
| `OwnerPlayer` | `BP_PlayerBase` 对象引用 | 玩家，4 个格子共用 |
| `Slot_1` ~ `Slot_4` | `W_SkillSlot` 对象引用 | 在 Designer 里选中子控件 → 「提升为变量」，名字改成 Slot_1..4 |
| `Tooltip` | `W_SkillTooltip` 对象引用 | 同上，提升为变量 |
| `RetryHandle` | Timer Handle | 玩家没生成时的重试计时器 |
| `bBound` | Boolean | 防止重复绑定派发器 |

### 3.5 `Event Construct`

```
Construct
→ Get Owning Player → Get Controlled Pawn → Cast To BP_PlayerBase
   ├─ 成功：
   │    1. Set OwnerPlayer = Cast 结果
   │    2. 4 个格子分别 Set OwnerPlayer = OwnerPlayer
   │    3. 4 个格子各调一次 RefreshSlot
   │    4. 若 bBound = false：
   │          Slot_1..4 → Bind Event to OnSlotHovered   → 自定义事件 HandleHover（Name, Desc）
   │          Slot_1..4 → Bind Event to OnSlotUnhovered → 自定义事件 HandleUnhover
   │          Set bBound = true
   └─ 失败：
        Set Timer by Event（0.2 秒，事件里重新走一遍上面这段）
        → 返回值存到 RetryHandle
```

| 自定义事件 | 内容 |
|---|---|
| `HandleHover(Name, Desc)` | `Tooltip` → 调它自己的 `ShowTooltip(Name, Desc)`（第四步写的） |
| `HandleUnhover` | `Tooltip` → `Set Visibility = Collapsed` |

⚠️ **不要在 `Construct` 里 `Create Widget` 自己**（会无限递归）。
⚠️ 绑定前先判断 `bBound`，否则每次 Construct 都会多绑一层，悬停时会重复触发。
⚠️ 用 `Set Timer by Event` 就一定要在 `Event Destruct` 里 `Clear and Invalidate Timer by Handle`，不然切场景后残留。

### 3.6 `Event Tick`

```
Tick
→ Slot_1 → RefreshCooldown
→ Slot_2 → RefreshCooldown
→ Slot_3 → RefreshCooldown
→ Slot_4 → RefreshCooldown
```

**天赋格（Slot_3）要额外加一句**——觉醒后技能类会变：

```
Slot_3 → Get CachedAbilityClass
       + OwnerPlayer → Get Ability Class For Input Tag (Input.Skill.Talent)
→ 不相等？ → Slot_3 → RefreshSlot
```

> 只比类，不读 CDO，每帧开销可以忽略。
> `CachedAbilityClass` 在 `W_SkillSlot` 里是**私有变量**，蓝图里要用「Get」节点读——如果读不到，
> 就在 `W_SkillSlot` 里加一个 `Get Cached Ability Class` 函数返回它。

---

## 四、建提示框 `W_SkillTooltip`

1. 新建 Widget Blueprint，命名 **`W_SkillTooltip`**。
2. 布局：

```
Canvas Panel (根，Visibility = Collapsed)
 └─ Border（背景色：黑，Alpha 0.8；Padding 12）
     └─ Vertical Box
          ├─ Txt_Title   （字号 18，加粗）
          └─ Txt_Body    （字号 13，Auto Wrap Text 勾上）
```

3. 变量：`Txt_Title` / `Txt_Body`（提升为变量即可，不用 Instance Editable）。
4. 函数 `ShowTooltip(Title: Text, Body: Text)`：

```
Set Txt_Title → Set Text = Title
Set Txt_Body  → Set Text = Body
根 Canvas Panel → Set Visibility = Visible
```

5. 根节点默认 `Visibility = Collapsed`。
6. （可选）跟随鼠标：`Get Mouse Position on Viewport` → `Set Position in Viewport`，加个偏移 `(16, 16)`。

> **解耦点**：以后要在提示框里加「耗蓝 / 伤害倍率 / 冷却」，只改这个控件，
> 技能栏那边一行都不用动。

---

## 五、挂到屏幕上（`Player_PC` 负责）

按项目约定，**UI 的创建归 `Player_PC`**，别放 `BP_PlayerBase`。

### 5.1 在 `Player_PC` 里加一个控件变量

照现有 `StatsWidget` 的做法，加 `SkillBarWidget`（类型 `W_SkillBar` 对象引用）。

### 5.2 `BeginPlay` 里创建

现有流程里接着写：

```
Event BeginPlay
→ Create Widget (Class = W_SkillBar, Owning Player = self)
→ Set SkillBarWidget = 返回值
→ Add To Viewport
```

### 5.3 只在战斗关卡显示（可选，但建议）

在 `Create Widget` 前面加一个分支：

```
Get Current Level Name
→ 比较：等于 "AwakingMap"？
   ├─ 是 → 不创建（觉醒界面不需要技能栏）
   └─ 否 → 走上面的 Create Widget 流程
```

> 用关卡名判断最省事。以后关卡多了，改成「关卡蓝图自己决定要不要 HUD」更干净。

---

## 六、清理 `BP_PlayerBase` 里的旧 UI 死节点

`BP_PlayerBase` 现在还挂着这些**已经没接线**的旧东西，留着会跟 `Player_PC` 那套打架：

**输入事件节点（全部删掉）**
- `IA_AttributeChanges`
- `IA_Setting`
- `IA_PlayerStatsPanel`
- `IA_Menu`

**UMG 相关节点（全部删掉）**
- `Create Widget`：`W_StatsPanel` / `W_Setting` / `W_PlayerManuWidget`
- `Add to Viewport`
- `Remove from Parent`
- `Set Input Mode (UI Only / Game and UI)`
- 变量：`Setting`、`bIsUIVisible`

**删之前先确认下面对应功能在 `Player_PC` 里已经能用**（我看 `Player_PC` 里都已引用了这些控件，应该没问题）：

| 功能 | 现在归谁 |
|---|---|
| 属性面板 `W_StatsPanel` | `Player_PC` ✅ |
| 属性变化飘字 `W_AttributeChange` | `Player_PC` ✅ |
| 设置界面 `W_Setting` | `Player_PC` ✅ |
| 暂停/主菜单 `W_PlayerManuWidget` | `Player_PC` ✅ |
| Boss 血条 `W_BossHealthBar` | `Player_PC` ✅ |
| 大招确认 `W_UltimateConfirm` | `Player_PC` ✅ |

> 删完编译一次，PIE 里把菜单、设置、属性面板、Boss 血条挨个点一遍，确认没被误伤。

---

## 七、验收清单

- [ ] 9 个技能类的 `Icon / Display Name / Description` 都填了（`Icon` 不是 `None`）
- [ ] 进战斗关卡 → 屏幕下方出现 4 个格子
- [ ] 4 个图标都正常显示（**不是白方块**）
- [ ] 4 个按键文字跟 `IMC 基础` 里的真实映射一致
- [ ] 按普攻 → 第 1 格灰罩出现，随时间从满到空；冷却结束灰罩和数字都消失
- [ ] 鼠标悬停格子 → 提示框出现，显示技能名 + 简介；移开消失
- [ ] 提示框不挡操作（`Visibility` 是 `Hit Test Invisible` 或 `Collapsed` 时不影响）
- [ ] 觉醒一个天赋再进战斗 → 第 3 格的图标/名字变成那个天赋的
- [ ] 没觉醒直接进战斗 → 第 3 格是空的/灰的，不报错
- [ ] 觉醒界面 `AwakingMap` 里看不到技能栏
- [ ] 删掉 `BP_PlayerBase` 旧节点后，菜单 / 设置 / 属性面板 / Boss 血条仍正常

---

## 八、排错表

| 现象 | 原因 | 怎么修 |
|---|---|---|
| 格子出现但图标是白块 | 用了 `Set Brush from Texture` 而不是软引用版 | 回 `W_SkillSlot` 的 `RefreshSlot`，图标必须走 `Set Brush from Soft Texture` |
| 图标空白但没报错 | 技能类 `Icon` 没填，或填了但贴图被删 | 检查技能类 Class Defaults 的 `MyAbility|UI` |
| 4 个格子全一样 | 子控件 `InputTag` 全没设，都是默认空标签 | 回 3.3，每个格子设不同标签 |
| 冷却灰罩不动 | Tick 里没调 `RefreshCooldown`，或 `Img_Cooldown` 的 Render Opacity 被别的绑定覆盖 | 回 3.6 |
| 悬停没反应 | 格子根节点 `Visibility` 是 `Self Hit Test Invisible`；或派发器没绑 | 改成 `Visible`；检查 3.5 的 Bind |
| 悬停重复弹/闪 | Construct 每次都在 Bind，绑了好几层 | 加 `bBound` 判断，Destruct 里解绑 |
| 第 3 格一直是旧的 | 觉醒后没重刷 | 回 3.6 的「天赋变化检测」 |
| 进战斗报空指针 | `Cast To BP_PlayerBase` 失败还继续用 | 失败分支只走重试，不要往下执行 |
| 技能栏挡住点击 | 根 Canvas 的 `Visibility` 设成了 `Visible` 且铺满全屏 | 只让格子区域可命中，其余用 `Self Hit Test Invisible` |

---

## 九、以后扩展时不用改这一步的东西

| 想做的事 | 要不要动技能栏 |
|---|---|
| 换技能图标/名字/简介 | ❌ 只改技能类 Class Defaults |
| 加新天赋元素 | ❌ 新建技能类 + 补图标即可 |
| 冷却时长改了 | ❌ 自动跟着变 |
| 灰罩换成转圈扫描 | ❌ 换材质，接口还是 Percent |
| 提示框加耗蓝/伤害 | ❌ 只改 `W_SkillTooltip` |
| 加第 5 格 | ✅ 复制一个 `W_SkillSlot`，换个 `InputTag` |
