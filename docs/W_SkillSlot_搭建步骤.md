# W_SkillSlot 技能格 搭建步骤（2026-10-26 复核版）

> 这份是「从零搭一个技能格 + 对照检查现有版本」用的。按顺序往下走，每一步都写了「应该长什么样」和「不对时会报什么错」。
> 改之前先备份：把 `Content/UMG/W_SkillSlot` 和 `W_SkillBar` 各复制一份（`W_SkillSlot_bak`），改坏了能整体回退。

---

## 零、先搞清楚数据从哪来

技能格自己不认识技能，它只做三件事：**按 InputTag 问玩家「这格该显示哪个技能」→ 拿技能类默认值里的图标/名字/简介 → 显示**。

```
W_SkillSlot(一个格子)
   │  InputTag = Input.Attack（在 W_SkillBar 里给每个实例填）
   ↓
OwnerPlayer（AMyPlayerBase）
   │  GetAbilityClassForInputTag(InputTag)
   ↓
UMyPlayerAbilitySystemComponent
   │  遍历已授予的技能规格，找 DynamicAbilityTags 里含这个 InputTag 的那条
   ↓
UMyGameplayAbility 子类（BP_GA_xxx）
   │  Get Class Defaults → Icon / DisplayName / Description
   ↓
Img_Icon / 名字文本 / 冷却文本
```

C++ 侧现成的三个查询函数（都在 `AMyPlayerBase` 上，蓝图可直接调）：

| 函数 | 返回 | 出处 |
|---|---|---|
| `GetAbilityClassForInputTag(InputTag)` | 技能类，查不到返回空 | [MyPlayerBase.cpp](file:///c:/UE_Projects/My_Awaking_Game/Source/My_Awaking_Game/Private/MyPlayerBase.cpp#L458-L463) |
| `GetCooldownRemainingForInputTag(InputTag)` | 剩余冷却秒数 | 同上 L465-L468 |
| `GetCooldownPercentForInputTag(InputTag)` | 冷却进度 0~1 | 同上 L470-L473 |

真正的查找逻辑在 ASC 里，用 `HasTagExact` 精确匹配动态标签（[MyPlayerAbilitySystemComponent.cpp](file:///c:/UE_Projects/My_Awaking_Game/Source/My_Awaking_Game/Private/MyPlayerAbilitySystemComponent.cpp#L14-L29)）。

四个输入标签（一刻都不能写错，也不能用 `Cooldown.*` 的冷却标签代替）：

| 格子 | InputTag | 默认按键 |
|---|---|---|
| Slot_1 | `Input.Attack` | 鼠标左键 |
| Slot_2 | `Input.Skill.Shared` | Q（或你设的键） |
| Slot_3 | `Input.Skill.Talent` | E |
| Slot_4 | `Input.Skill.Ultimate` | R |

标签定义在 [MyGameplayTags.cpp](file:///c:/UE_Projects/My_Awaking_Game/Source/My_Awaking_Game/Private/MyGameplayTags.cpp#L23-L26)。

---

## 一、控件结构（W_SkillSlot 设计器）

### 1. 必需控件（名字不要改）

| 控件名 | 类型 | 作用 |
|---|---|---|
| `Img_Icon` | Image | 技能图标 |
| `Img_Cooldown` | Image | 冷却遮罩（从上往下的圆环/色块） |
| `Txt_Key` | TextBlock | 按键提示（「鼠标左键」「Q」） |
| `Txt_Cooldown` | TextBlock | 冷却剩余秒数 |

### 2. 推荐层级

```
SizeBox（100 × 100，或者你想要的格子大小）
└─ Overlay
   ├─ Img_Icon        （铺满，Padding 0）
   ├─ Img_Cooldown    （铺满，初始 Render Opacity = 0）
   ├─ Txt_Cooldown    （锚点居中偏上，字体 14，颜色白）
   └─ Txt_Key         （锚点左下，字体 12，颜色白）
```

### 3. 几个必须处理的细节

- **`Img_Icon` 的默认 Brush 不要留空**。空 Image 会渲染成一整块纯白，四个格子连起来就是一条白条（就是之前画面里那条）。给它指定一张深色圆角底图，或者直接铺一张占位图。
- **`Img_Cooldown` 初始 `Render Opacity = 0`**，没冷却时看不见。
- 如果以后要做**悬停提示**，格子的根节点 / `Img_Icon` 的 `Visibility` 必须是 `Visible`，不能是 `SelfHitTestInvisible`（那样收不到 Hover 事件）。
- 格子尺寸建议 **100 × 100 左右**，四个格子之间留 8~12 的间距。200×200 四连会糊成一大块。

---

## 二、变量表（W_SkillSlot）

| 变量名 | 类型 | 实例可编辑 | 默认值 | 用途 |
|---|---|---|---|---|
| `InputTag` | Gameplay Tag | **必须勾** | 空 | 本格占哪个输入槽，在 W_SkillBar 里逐个填 |
| `KeyText` | Text | **必须勾** | 空 | 按键提示文字 |
| `OwnerPlayer` | BP_PlayerBase（对象引用） | 不用 | 空 | 玩家引用，运行时赋值 |
| `CachedAbilityClass` | MyGameplayAbility（类引用） | 不用 | 空 | 缓存当前技能类（可选） |
| `CachedDisplayName` | Text | 不用 | 空 | 缓存技能名（给悬停提示用） |
| `CachedDescription` | Text | 不用 | 空 | 缓存简介（给悬停提示用） |

> 「实例可编辑」在哪：我的蓝图 → 变量列表里选中变量 → 右侧细节面板 → **Instance Editable** 打勾 → 编译。
> 只有勾了，`W_SkillBar` 的设计器里选中 `Slot_N` 时，细节面板才会出现 `Input Tag` / `Key Text` 这两项。
>
> **类默认值必须清空**：`InputTag` 留空、`KeyText` 留空、`OwnerPlayer` 空。以前这里残留过 `Cooldown.Skill.Basic.Attack` 和文本「4」，会污染所有实例。

---

## 三、`RefreshSlot` 函数（核心）

### 1. 目标逻辑

```
进来 → 拿玩家 → 问「这格是哪个技能」
   ├ 没玩家 / 没技能 → 把格子清空 / 什么都不做，直接结束
   └ 有技能 → 把图标、名字、简介写进控件
```

### 2. 推荐接线（照着连）

```
[RefreshSlot 入口]
   │
   ▼
[Get Owning Player Pawn] → [Cast To BP_PlayerBase]
   │ 成功                                       │ Cast Failed
   ▼                                            ▼
[Is Valid Class]                                什么都不接（结束）
   Class = [GetAbilityClassForInputTag]
             Target = Cast 的 As BP Player Base
             InputTag = 本控件的 InputTag
   │
   ├ true
   │  ▼
   │ [Set CachedAbilityClass] = 同一个 ReturnValue
   │  ▼
   │ [Img_Icon → Set Brush from Soft Texture]
   │    SoftTexture = [Get Class Defaults(CachedAbilityClass)].Icon
   │    Match Size = 不勾
   │  ▼
   │ [Set CachedDisplayName] = [Get Class Defaults].DisplayName
   │  ▼
   │ [Set CachedDescription] = [Get Class Defaults].Description
   │  ▼
   │ [Txt_Key → Set Text] = 本控件的 KeyText
   │  ▼
   │ [Img_Icon → Set Visibility] = Visible   （配合下面的清空逻辑）
   │
   └ false
      ▼
      [Img_Icon → Set Visibility] = Hidden
      ▼
      [Txt_Cooldown → Set Text] = 空
      ▼
      [Txt_Key → Set Text] = 空
      （然后结束，不要接显示链）
```

### 3. 三个容易连错的地方

1. **`GetAbilityClassForInputTag` 的 Target 要接 Cast 的 `As BP Player Base`**，不要接 `Get Owning Player Pawn`（那是 Pawn 基类，编译不过），也不要接 `OwnerPlayer` 变量（可能是空）。
2. **`Get Class Defaults` 的 Class 直接接函数返回的类**，不要接 `CachedAbilityClass` 变量再读一遍。接变量会遇到「Set 还没执行，纯节点先求值」的顺序坑，而且变量默认是空的，会报 `正在尝试从属性 CachedAbilityClass 读取类`。
3. **不要用「新类 == 旧类才刷新」这种判断**。第一次两个都是空、判等为真，就会拿空类去取 CDO → 一进关卡必报 12 条红字。要判断就用 `Is Valid Class`。

### 4. `Get Class Defaults` 要勾哪几项

选中 `Get Class Defaults` 节点 → 细节面板里只显示勾了的那几个属性。勾：

- `Icon`
- `Display Name`
- `Description`

（其余 `Montage`、`HitDelay` 之类不用显示，图面清爽。）

---

## 四、`RefreshCooldown` 函数（冷却）

### 1. 推荐逻辑

```
进来 → 没 OwnerPlayer？ → 是：Txt_Cooldown 清空、Img_Cooldown 透明度 0，结束
     → 否：
        剩余 = OwnerPlayer → GetCooldownRemainingForInputTag(InputTag)
        进度 = OwnerPlayer → GetCooldownPercentForInputTag(InputTag)
        if 剩余 > 0 ：
            Txt_Cooldown = 向上取整(剩余)  （比如「3」）
            Img_Cooldown 渲染不透明度 = 进度
        else ：
            Txt_Cooldown = 空文本
            Img_Cooldown 渲染不透明度 = 0
```

### 2. 注意

- **不要无条件写 `0`**。之前画面里那排「0 0 0 0」就是「冷却为 0 时也照写数字」造成的，看起来像四个空格子坏了。
- 每次调用前判 `OwnerPlayer` 是否有效，避免「在没有 OwnerPlayer 的格子上每帧刷红字」。
- 这个函数由谁调：目前是 `W_SkillBar` 的 `Tick` 对四个 `Slot` 各调一次（见第六节）。

---

## 五、`Construct` 事件（W_SkillSlot）

### 1. 必须做的事

```
Event Construct
   ▼
Set OwnerPlayer = [Get Owning Player → Get Controlled Pawn → Cast To BP_PlayerBase]（Cast 成功才 Set）
   ▼
[Delay 0.5]
   ▼
RefreshSlot
```

### 2. 为什么必须延时再刷一次

进关卡的真实顺序是：

```
PlayerController.BeginPlay（创建技能栏 → Slot 构造 → RefreshSlot）
        ↓ 先
Pawn.BeginPlay（GrantDefaultAbilities：授予普攻 / 通用 / 大招，天赋和职业技能也在这里补）
        ↓ 后
```

也就是说 `Slot` 构造时，玩家对象已经有了（所以 `GetOwningPlayerPawn` 能 Cast 成功），**但技能还没授予**，`GetAbilityClassForInputTag` 只能返回空。0.5 秒后再刷一次，技能就都在了。

> 不加 Delay 的典型症状：`Is Valid Class` 恒为 false、只有 false 分支的打印、格子永远空白。

### 3. 备选（更稳）方案：循环重试

如果担心 0.5 秒不够（低帧率、加载慢），可以在 false 分支里做重试：

```
Is Valid Class == false
   → 计数 < 10 ？
       是 → Set Timer by Function Name（Function Name = "RefreshSlot"，Time = 0.2，Looping = 不勾）
       否 → 停止，别刷了
   → 计数 +1
```

拿到有效类后把计数清零。

---

## 六、W_SkillBar 侧（四个实例）

### 1. 放四个格子

```
W_SkillBar
└─ CanvasPanel
   └─ HB_Slots（Horizontal Box）
      ├─ Slot_1（W_SkillSlot 实例）
      ├─ Slot_2
      ├─ Slot_3
      └─ Slot_4
```

### 2. 每个实例要填的值

选中 `Slot_N` → 细节面板 → 找到 `Input Tag` / `Key Text`：

| 实例 | Input Tag | Key Text |
|---|---|---|
| Slot_1 | `Input.Attack` | 鼠标左键 |
| Slot_2 | `Input.Skill.Shared` | Q |
| Slot_3 | `Input.Skill.Talent` | E |
| Slot_4 | `Input.Skill.Ultimate` | R |

> 如果细节面板看不到这两项，回第二节确认 `W_SkillSlot` 里变量勾了「实例可编辑」，并重新编译 `W_SkillSlot`。

### 3. 布局

- `HB_Slots` 的每个格子（`SlotSize`）建议 100 × 100
- `HB_Slots` 加 `Slot Padding`，左右各 6~8
- 整个 `HB_Slots` 锚定屏幕下方居中

### 4. 构造与 Tick

```
Event Construct
   ▼
Get Player Pawn(0) → Cast To BP_PlayerBase
   ├ 成功 → Slot_1.Set OwnerPlayer / Slot_2 / Slot_3 / Slot_4
   └ 失败 → 结束
   ▼
Delay 0.5 → Slot_1.RefreshSlot → Slot_2.RefreshSlot → Slot_3.RefreshSlot → Slot_4.RefreshSlot

Event Tick
   ▼
Slot_1.RefreshCooldown → Slot_2 → Slot_3 → Slot_4
```

> 每个 `Set OwnerPlayer` / `RefreshSlot` / `RefreshCooldown` 调之前，最好判一下 Slot 是否有效（`Is Valid`），省得开局那一帧刷红字。

### 5. 创建它的地方（Player_PC）

`Create Widget` 的 **Owning Player 必须接 Self**（PlayerController）。否则格子里的 `Get Owning Player` / `Get Owning Player Pawn` 全是空。

---

## 七、技能蓝图侧（图标 / 名字 / 简介）

打开每个 `BP_GA_*`（还有 `BP_Boss_Skill`）：

类默认值 → `MyAbility|UI` 分类：

| 属性 | 填什么 |
|---|---|
| `Icon` | 从 `Content/SkillIcons` 选对应贴图（火天赋选 `huo_A_燎原势`，以此类推） |
| `Display Name` | 技能名 |
| `Description` | 两三句简介 |

> 这三个属性定义在 [MyGameplayAbility.h](file:///c:/UE_Projects/My_Awaking_Game/Source/My_Awaking_Game/Public/MyGameplayAbility.h#L52-L62)。
> 填完记得**保存**（编译不等于保存）。

对应关系参考：

| 技能蓝图 | 图标 |
|---|---|
| BP_GA_MyBasicAttack | 挑一张通用的 |
| BP_GA_WarriorAttack | `warrior_横扫千军` |
| BP_GA_MageAttack | `mage_灵能穿刺` |
| BP_GA_Ultimate | `dazhao_A_灵能穿刺` 之类 |
| BP_GA_Talent_Metal | `jin_A_千刃织网` |
| BP_GA_Talent_Wood | `mu_A_藤蔓囚笼` |
| BP_GA_Talent_Water | `shui_A_寒潮过境` |
| BP_GA_Talent_Fire | `huo_A_燎原势` |
| BP_GA_Talent_Earth | `tu_A_崩山地裂` |
| BP_GA_Talent_Omni | `quan_A_五行轮转` |

---

## 八、验证顺序（每步都该有结果）

| 步骤 | 怎么验 | 期望 |
|---|---|---|
| 1 | `RefreshSlot` 里临时 Print `InputTag` + `OwnerPlayer` | 四个格子分别打出四个不同的 `Input.*`，OwnerPlayer 是 `BP_PlayerBase_C_0` |
| 2 | Print `GetAbilityClassForInputTag` 的返回值 | 第一帧可能是 None；0.5 秒后应该是 `BP_GA_xxx_C` |
| 3 | 看屏幕 | 图标出现、`Txt_Key` 显示按键 |
| 4 | 放一个技能 | `Txt_Cooldown` 显示秒数，`Img_Cooldown` 出现遮罩；冷却结束变空、遮罩消失 |
| 5 | 看日志 | 没有 `无访问` / `CachedAbilityClass` 相关报错 |

验证完记得把调试用的 `Print String` 删掉或关掉。

---

## 九、排查表（对号入座）

| 现象 / 报错 | 真正原因 | 改法 |
|---|---|---|
| `「无访问」正在尝试从属性 CachedAbilityClass 读取类`（一次 12 条） | `Get Class Defaults` 的 Class 接了一个空的类变量 | Class 直接接 `GetAbilityClassForInputTag` 的返回值；不要接空的 `CachedAbilityClass` |
| `「无访问」正在尝试读取属性 OwnerPlayer`（每帧刷） | 被调用的 Slot 对象本身是空，或者 Slot 的 `OwnerPlayer` 没赋值 | 调 `RefreshSlot` / `RefreshCooldown` 前判 Slot 有效；在 Construct 里给 Slot 赋 `OwnerPlayer` |
| `Is Valid Class` 一直是 false，只有 false 分支打印 | 刷新太早，技能还没授予；或这格真的没装技能 | Construct 里加 `Delay 0.5 → RefreshSlot`；再查 `BP_PlayerBase` 类默认值里技能类是否填了 |
| 四个格子显示「0 0 0 0」 | 冷却为 0 时也照写文本 | `RefreshCooldown` 里冷却为 0 时写空字符串、遮罩透明度 0 |
| 一条纯白长条，没有图标 | `Img_Icon` 默认 Brush 为空（白）+ 格子 200×200 无间距 | 给 `Img_Icon` 指定占位底图；格子改 100×100 左右并加间距 |
| 技能格有图标但按键文字是空白 | `KeyText` 没填（实例上） | 在 `W_SkillBar` 里给四个实例填 `Key Text` |
| 改了 `W_SkillSlot` 的类默认值，结果四个格子全一样 | 改的是**类默认值**，不是**实例值** | 类默认值清空；逐个实例填 InputTag / KeyText |
| 悬停没有提示 | `W_SkillTooltip` 没接，且格子是 `SelfHitTestInvisible` 收不到 Hover | 最后再做；把格子和 `Img_Icon` 的 Visibility 改成 Visible，再绑 On Hovered / On Unhovered |

---

## 十、以后要扩展时，往哪插

按现在的拆法，下面几件事都不用改结构：

| 想加什么 | 插在哪 |
|---|---|
| 第 5、6 个格子 | `W_SkillBar` 里再拖一个 `W_SkillSlot`，填新的 `InputTag`；`RefreshSlot` / `RefreshCooldown` 都是按格子自己的 InputTag 走，不需要改 |
| 换技能图标（升级/皮肤） | 只改 `BP_GA_*` 的 `Icon`，UI 不动 |
| 悬停显示名字+简介 | `CachedDisplayName` / `CachedDescription` 已经是缓存的，直接在 `W_SkillBar` 里弹 `W_SkillTooltip` 就行 |
| 冷却样式（圆环 / 灰度） | 只改 `Img_Cooldown` 的材质和 `RefreshCooldown` 里的透明度逻辑 |
| 技能被禁用 / 蓝不够时变灰 | `RefreshSlot` 里再加一段「可用性」判断，输出到 `Img_Icon` 的颜色 |
| 不靠 Delay，靠事件刷新 | C++ 在 ASC 授予完技能后广播一个委托，`W_SkillBar` 收到就调四个 `RefreshSlot`。这是最干净的方案，但需要改 `MyPlayerAbilitySystemComponent` |

---

## 附：检查清单（照着打勾）

- [ ] `W_SkillSlot` 里 `InputTag`、`KeyText` 勾了「实例可编辑」
- [ ] `W_SkillSlot` 类默认值：InputTag 空、KeyText 空、OwnerPlayer 空
- [ ] `W_SkillSlot` 四个控件名正确：`Img_Icon` / `Img_Cooldown` / `Txt_Key` / `Txt_Cooldown`
- [ ] `Img_Icon` 有默认底图（不是空 Brush）
- [ ] `RefreshSlot`：Cast 包住查询，`Is Valid Class` 分支，true 显示 / false 清空
- [ ] `RefreshSlot` 里没有「相等才刷新」的判断
- [ ] `Get Class Defaults` 的 Class 接的是查询返回值
- [ ] `Construct` 里有 `Delay 0.5 → RefreshSlot`
- [ ] `RefreshCooldown`：冷却为 0 时清空文本、遮罩透明度 0
- [ ] `W_SkillBar`：四个实例的 InputTag / KeyText 都填了
- [ ] `W_SkillBar` 的 `Create Widget` Owning Player 接的是 Self
- [ ] `W_SkillBar` Construct 里给四个 Slot 赋了 OwnerPlayer
- [ ] 10 个 `BP_GA_*` 的 Icon / DisplayName / Description 都填了并**保存**
- [ ] PIE 日志里没有 `CachedAbilityClass` / `OwnerPlayer` 的报错
