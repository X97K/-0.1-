# 技能栏 UI 搭建步骤（图标 + 按键提示 + 悬停简介 + 冷却）

> 对应需求：「显示玩家按的哪几个技能」「鼠标碰到技能时显示技能的简单介绍」
>
> 📌 **2026-10-24 更新**：进度核对 + 剩余可执行步骤见 `技能栏UI搭建步骤_剩余部分.md`。

---

## 零、先搞清楚数据从哪来（C++ 已经给你备好了）

UI 要显示 4 样东西，来源如下：

| 显示项 | 从哪来 | 谁提供 |
|---|---|---|
| 技能图标 | 技能类的 `Icon`（软引用） | C++ 已在技能父类上开好字段，你在 BP 子类里填 |
| 技能名 | 技能类的 `DisplayName` | 同上 |
| 技能简介 | 技能类的 `Description` | 同上 |
| 冷却进度 / 剩余秒数 | ASC 的查询函数 | C++ 已给好 3 个查询接口 |
| 按键提示文字 | 你的键位系统 / 先手填 | 见第五步 |

### C++ 这次新加的东西（**加在「玩家」身上**，UMG 里直接就能调到，全是只读）

| 蓝图节点（目标是 `BP_PlayerBase`） | 作用 |
|---|---|
| `Get Ability Class For Input Tag` | 传入输入槽（`Input.Attack` 等），返回**当前装在那个槽上的技能类**。UI 拿到它就能读图标/名字/简介 |
| `Get Cooldown Remaining For Input Tag` | 传入输入槽，返回冷却**还剩几秒**（0 = 没在冷却） |
| `Get Cooldown Percent For Input Tag` | 传入输入槽，返回冷却**进度 0~1**（1 = 刚按下，0 = 已就绪）。除零保护在 C++ 做了，蓝图直接接进度条 |

> **为什么挂玩家身上而不是挂 ASC**：UMG 里手上只有一个「玩家」对象；
> 要拿 ASC 还得先 Cast 到 `UMyPlayerAbilitySystemComponent`，多一步容易忘。
> 玩家这一层直接转发给 ASC，UI 侧少写一个 Cast、跟血条那套 `Get Health Percent` 写法保持一致。
> （同样的三个函数 ASC 上也有一份，留给以后进阶场景用。）

技能父类 `MyGameplayAbility` 上新开了 **`MyAbility|UI`** 分类，三个字段：
`Icon`（软引用贴图）/ `DisplayName`（文本）/ `Description`（文本），**都可以留空**。

> **为什么冷却查询要自己写 C++**：冷却查询必须和引擎「真正卡住技能按键」的判断用同一套查询，
> 否则会出现「UI 显示冷却好了，但按键没反应」这种查不出来的鬼问题。C++ 里就是这么对齐的。

**为什么这样设计最省事**：UI 永远只问一句「这个槽上现在装的是哪个技能」，
然后读那个技能的配置。所以——
**你以后换技能、觉醒抽到别的天赋、加新技能，UI 一个字都不用改。**

---

## 一、给每个技能类填图标 / 名字 / 简介

打开技能的表现蓝图（**父类是 C++ 技能基类**的那种）。**注意实际文件名跟早期草稿不一样**，按下面这张表找：

| 输入槽 | 技能蓝图 | 所在目录 |
|---|---|---|
| `Input.Attack` | `BP_GA_MyBasicAttack` | `Content/BP_Player/动画/动画/` |
| `Input.Skill.Shared` | `BP_GA_WarriorAttack` / `BP_GA_MageAttack`（按职业） | `Content/BP_Player/动画/动画/职业技能/` |
| `Input.Skill.Talent` | `BP_GA_Talent_Earth` / `Fire` / `Metal` / `Water` / `Wood` / `Omni` | `Content/BP_Player/动画/动画/天赋技能/` |
| `Input.Skill.Ultimate` | `BP_GA_Ultimate` | `Content/BP_Player/动画/动画/` |

> 御兽师的 `Input.Skill.Shared` 技能还没建，第 2 格暂时只有战士 / 法师。

1. 顶部工具栏「**类默认值**」
2. 细节面板找 **`MyAbility|UI`** 分类：
   - `Icon`：拖你的图标贴图进来 —— 这一格存的是**软引用**，只是路径，不占内存
   - `Display Name`：技能的显示名，例：`烈焰斩`
   - `Description`：两三句简介，鼠标悬停时显示，例：`对附近敌人造成火属性伤害，冷却 8 秒`
3. 编译 + 保存

**哪些技能要填**：

| 输入槽（后面 UI 要用这个标签） | 技能 | 图标 |
|---|---|---|
| `Input.Attack` | 普攻 | 挥砍图标 |
| `Input.Skill.Shared` | 通用攻击技能 | 范围技图标 |
| `Input.Skill.Talent` | 天赋技能（**动态**，见下） | 6 个元素各一个 |
| `Input.Skill.Ultimate` | 大招 | 斩杀图标 |

> **天赋技能要填 6 个**（`BP_GA_Talent_Earth` / `Fire` / `Metal` / `Water` / `Wood` / `Omni`），
> 因为第 3 格显示哪个取决于玩家觉醒了什么。
>
> **天赋图标你可能要在两处填同一张图**：觉醒界面（`W_AwakeWidget`）读的是 `DT_Talent` 里那列图标，
> 技能栏这格读的是技能类上的 `Icon`。一个是「天赋池展示」，一个是「已装备技能」，算两回事，
> 填同一张图就行。

---

## 二、建一个可复用的「技能格」子控件 `W_SkillSlot`

**核心思路：4 个格子是**同一个**控件，只是喂了不同的输入标签。**
以后要加第 5 个技能格，复制一个子控件换标签就行，不用动逻辑。

1. `Content/UMG` 右键 → User Interface → Widget Blueprint → 命名 `W_SkillSlot`
2. 设计器里摆好这几个控件（建议用一个 `Size Box` 固定成正方形）：

| 控件 | 命名 | 用途 |
|---|---|---|
| Image | `Img_Icon` | 技能图标 |
| Text 或 Image | `Txt_Key` | 按键提示（例：`J`） |
| Image | `Img_Cooldown` | 冷却灰罩（盖在图标上，用半透明黑） |
| Text | `Txt_Cooldown` | 冷却剩余秒数（例：`6`） |

3. 在「我的蓝图」里加变量：

| 变量名 | 类型 | 用途 |
|---|---|---|
| `InputTag` | Gameplay Tag | 勾选 **Instance Editable**，让父控件能分别设成 4 个不同的槽 |
| `OwnerPlayer` | `BP_PlayerBase`（对象引用） | 玩家，父控件塞进来（UI 直接问它，不用去拿 ASC） |
| `CachedAbilityClass` | Class（类引用，基类 `MyGameplayAbility`） | 缓存「当前这个槽是哪个技能」 |
| `CachedDisplayName` | Text | 缓存技能名，给悬停提示用 |
| `CachedDescription` | Text | 缓存简介，给悬停提示用 |
| `KeyText` | Text | 按键提示文字，勾 **Instance Editable**，父控件填 |

> **`InputTag` 的类型要选 Gameplay Tag**，4 个格子分别设成
> `Input.Attack` / `Input.Skill.Shared` / `Input.Skill.Talent` / `Input.Skill.Ultimate`。
> 这些标签在你工程的标签字典 `MyGameplayTags.h` 里，编辑器里能直接搜到。

### 函数 `RefreshSlot`（把图标/名字/简介读出来）

```
RefreshSlot：
  1. 检查 OwnerPlayer 和 InputTag 有效（无效直接返回）
  2. CachedAbilityClass = OwnerPlayer → Get Ability Class For Input Tag (InputTag)
  3. 判断 CachedAbilityClass 有效（没觉醒时天赋槽就是空的 → 返回，格子显示成灰/空）
  4. Get Class Defaults (CachedAbilityClass)        ← ⚠️ 蓝图里就叫 Get Class Defaults
         ├─ Icon         → Img_Icon → Set Brush from Soft Texture   ← ⚠️ 一定要用这个节点
         ├─ Display Name → CachedDisplayName
         └─ Description  → CachedDescription
  5. Txt_Key → Set Text (KeyText)
```

> ⚠️ **图标必须用 `Set Brush from Soft Texture`**，不要用「Set Brush from Texture」+ 自动转换节点
> —— 后者在这个项目里出过白方块问题（软引用资产转换失败）。上面这行注释就是防这个坑。
>
> ⚠️ **蓝图里没有 "Get Class Default Object" 这个节点**（那是 C++ 的叫法 `UClass::GetDefaultObject()`），
> 蓝图里能用的是 **`Get Class Defaults`**：把 `CachedAbilityClass` 接到它的 `Class` 引脚，
> 它就直接吐出 `Icon` / `Display Name` / `Description` 这些默认值引脚。
>
> ⚠️ **不需要再 `Cast To MyGameplayAbility`**：蓝图里根本拿不到那个 CDO 对象，所以这个 Cast 用不上，删掉即可。
> （早期草稿写 Cast 是按"先拿 CDO 对象再 Cast"那条路写的，那条路在蓝图里走不通。）
>
> `Get Class Defaults` 的输出引脚是按类上"可蓝图读"的属性列出来的，数量不少；
> `Icon / Display Name / Description` 在 `MyAbility|UI` 那一组里，耐心翻一下。

### 函数 `RefreshCooldown`（刷冷却，每帧都能调）

```
RefreshCooldown：
  1. 检查 OwnerPlayer 和 InputTag
  2. Img_Cooldown → Set Render Opacity
        = OwnerPlayer → Get Cooldown Percent For Input Tag (InputTag)
        （返回 0~1，正好当透明度用：1 = 全黑刚按下，0 = 透明已就绪）
  3. Txt_Cooldown → Set Text
        = 把 OwnerPlayer → Get Cooldown Remaining For Input Tag (InputTag) 的秒数
          向上取整成整数（Ceil），再转成文字
          （剩余 <= 0 时把 Txt_Cooldown 设成空文字，别显示 "0"）
```

> 想做得更好看就换成「转圈扫描」的材质，但**接口是同一个**（喂 Percent），
> 所以以后换表现不用改逻辑 —— 这就是把「逻辑」和「表现」分开的好处。

### 悬停显示简介

- ⚠️ 这两个事件**不在 Image 上找**（Image 的 Events 里只有"鼠标按钮按下"之类，没有悬停）。
  `On Hovered` / `On Unhovered` 是**控件自身（UserWidget）**级别的事件 —— 要到 **`W_SkillSlot` 的「事件图表」**里
  右键搜 `On Hovered` / `On Unhovered` 才加得出来：
  - `Event On Hovered` → 调用事件分配器 `OnSlotHovered`（带出 `CachedDisplayName` / `CachedDescription`）
  - `Event On Unhovered` → 调用 `OnSlotUnhovered`
  - 前提：控件得"能被鼠标命中"，即根节点 / 图标的 `Visibility` 必须是 `Vwisible`（不能是 Self Hit Test Invisible）
- 子控件自己不负责弹提示框，**只往上抛事件**，由父控件决定提示框长什么样

---

## 三、建「技能栏」`W_SkillBar`

1. 新建 Widget Blueprint `W_SkillBar`
2. 放 4 个 `W_SkillSlot` 子控件（拖进去后在细节面板设它的可编辑变量）：
   - 格子1：`InputTag = Input.Attack`，`KeyText = J`
   - 格子2：`InputTag = Input.Skill.Shared`，`KeyText = K`
   - 格子3：`InputTag = Input.Skill.Talent`，`KeyText = L`
   - 格子4：`InputTag = Input.Skill.Ultimate`，`KeyText = U`
   - （按键文字先按你 `IMC_Default` 里的实际映射填）
3. 再放一个 `W_SkillTooltip`（第四步建）默认隐藏，用于悬停时显示
4. 变量：`OwnerPlayer`（`BP_PlayerBase` 类型）

### Event Graph

```
Event Construct
  → 尝试 Cast To BP_PlayerBase (Get Owning Player Pawn)
        ├─ 成功 → SET OwnerPlayer
        │         → 把 OwnerPlayer 塞给 4 个格子的 OwnerPlayer
        │         → 4 个格子各调一次 RefreshSlot    （初始化：读图标/名字/简介）
        │         → Bind Event to OwnerPlayer 的 On Attribute Changed（可选，见下）
        └─ 失败 → Set Timer by Event (0.2 秒) → 绕回 Cast 重试
                  （玩家可能比 UI 晚生成，跟 W_StatsPanel 里那套重试环一个套路）
```

```
Event Tick
  → 4 个格子各调一次 RefreshCooldown
```

> **为什么初始化只调一次 `RefreshSlot`、Tick 里只刷冷却**：
> 图标/名字/简介是**配置数据**，不会每帧变，读一次缓存起来就够；
> 每秒都去 `Get Class Default Object` 是白费性能。
> **只有一种情况要重新调 `RefreshSlot`：换天赋的时候**（见下面的注意点）。

### ⚠️ 天赋格会"变"，要重新刷

觉醒抽到天赋后，第 3 格装的技能类变了，但 UI 不会自己知道。两个做法：

- **简单做法**：觉醒完切关卡，UI 重新 `Construct` 自然会重读一次 —— 如果你每次战斗都重新建 HUD，就不用管
- **保险做法**：在 `Event Tick` 里加一句判断 —— `CachedAbilityClass != Get Ability Class For Input Tag` 就重调
  `RefreshSlot`（只比类，不读 CDO，开销很小）

### 悬停提示

```
格子 OnSlotHovered (Name, Desc)
  → 提示框 Set 标题 = Name / 正文 = Desc
  → 提示框 Set Visibility = Visible
  → 把提示框挪到鼠标位置（Get Mouse Position on Platform / Viewport）

格子 OnSlotUnhovered
  → 提示框 Set Visibility = Collapsed
```

---

## 四、建提示框 `W_SkillTooltip`

1. 新建 Widget Blueprint `W_SkillTooltip`
2. 摆：一个 `Border`（背景 + 半透明）→ 里面一个 `Vertical Box` → 上 `Text`（技能名，字号大点）下 `Text`（简介，自动换行）
3. 变量：`TooltipTitle` / `TooltipBody`（Text，勾 Instance Editable）
4. 根节点默认 `Visibility = Collapsed`

> **拆解建议**：提示框里以后想加「伤害倍率 / 冷却秒数 / 消耗蓝量」，
> 只要往 Vertical Box 里再加行，**不用改技能栏那边**。

---

## 五、按键提示文字怎么来

分两步走，先能看见，再自动化：

- **现在**：在 `W_SkillBar` 里手填 4 个 `KeyText`（照 `IMC_Default` 的实际映射）
- **以后（可选）**：你项目有自定义键位系统（`EnhancedInputUserSettings` + `DT_KeyBind`），
  想让 HUD 跟着改键实时变，就从用户设置里查「这个 InputAction 现在绑的是哪个键」，
  查到后 Set 到格子的 `KeyText` 上。这块要单独做，等技能栏跑通了再加

---

## 六、把技能栏挂到屏幕上

- 建议做成一个常驻 HUD：新建 `W_CombatHUD`，里面放 `W_StatsPanel` + `W_SkillBar`（左右下角摆好）
- **创建位置：由 `Player_PC` 负责，不要放 `BP_PlayerBase`**
  —— 按项目约定，UI 的创建 / 开关统一归 `Player_PC`，Pawn 层不碰 UI。
  现在 `W_StatsPanel` / `W_AttributeChange` 就是这么建的，技能栏照同一套来：
  `Player_PC` 的 `Event BeginPlay`（或第一次进战斗时）：`Create Widget (W_CombatHUD)` → `Add to Viewport`
- ⚠️ **顺手清掉 `BP_PlayerBase` 里残留的旧 UI 节点**：4 个 `IA_*` 输入事件
  （`IA_AttributeChanges` / `IA_Setting` / `IA_PlayerStatsPanel` / `IA_Menu`）、
  `Create Widget (W_StatsPanel / W_Setting / W_PlayerManuWidget)`、`Add to Viewport`、`Remove from Parent`、
  `Set Input Mode`、变量 `Setting` / `bIsUIVisible`。它们已经没接线、是**死节点**，留着会跟 `Player_PC` 那套打架。
- **只在战斗关卡显示**：`AwakingMap` 里不需要技能栏
  （最简单：在 `W_CombatHUD` 的 `Construct` 里判断 `Get Current Level Name != AwakingMap`，
   或者干脆让战斗关卡的 GameMode / 关卡蓝图负责创建）

---

## 七、验收清单

- [ ] 进战斗关卡 → 技能栏出现 4 个格子，图标都显示（**不是白方块**）
- [ ] 4 个格子的按键文字跟你 `IMC_Default` 里的一致
- [ ] 按普攻 → 第 1 格立刻变灰，灰罩随时间从满到空
- [ ] 冷却结束时灰罩消失，倒计时数字消失
- [ ] 鼠标悬停某个格子 → 出提示框，显示技能名 + 简介；移开 → 消失
- [ ] **觉醒一个天赋再进战斗 → 第 3 格的图标/名字是那个天赋的**（这条验证"动态格子"通了）
- [ ] 没觉醒就进战斗 → 第 3 格是空的/灰的，不报错
- [ ] 图标是软引用加载的：把某个图标贴图删掉再进游戏 → 只该看到默认图，不该崩

---

## 八、以后扩展时不用改 UI 的几件事

| 想做的事 | 要不要动 UI |
|---|---|
| 换某个技能的图标/名字/简介 | ❌ 只改技能类 Class Defaults |
| 加一个新技能 / 新天赋元素 | ❌ 技能栏按槽读，自动就显示 |
| 冷却时长改了 | ❌ 自动跟着变（读的是实际生效的时长） |
| 把冷却灰罩换成转圈扫描动画 | ❌ 换材质即可，接口还是 Percent |
| 提示框里加"伤害/耗蓝" | ❌ 只动提示框控件 |
| 加第 5 个技能格 | ✅ 复制一个 `W_SkillSlot`，换个 `InputTag` 标签（逻辑不用改） |
