# 技能系统 · 玩家与 Boss 技能修改指南

> 这份文档解决三件事：
> 1. 技能相关的 C++ 到底在哪、谁管什么
> 2. 想改数值 / 加技能 / 改机制，具体去哪个文件、动哪一行
> 3. 改完之后怎么验证、有哪些坑
>
> 结论先放这儿：**90% 的改动只需要在构造函数里改数字；只有"新机制"才需要重写 `ExecuteHit()`。**

---

## 一、整体分层（先建立地图）

```
                  UGameplayAbility（引擎基类）
                            ↑
                  UMyGameplayAbility          ← 所有技能的父类：统一流程 + 全部可调字段
                            ↑
     ┌──────────────┬───────────────┬──────────────────┬───────────────┐
  MyBasicAttack  MySharedAttack  MyUltimateAbility  MyTalentAbility     MyBoss*Ability
   （普攻）        （职业通用）      （大招）         ↑  6 个元素子类      （4 个 Boss 招式）
                                                MyTalentAbilities.h/.cpp
```

| 层 | 放在哪 | 负责什么 |
|---|---|---|
| **流程层** | `MyGameplayAbility.cpp` | 激活 → 扣蓝 → 挂冷却 → 播动画 → 延迟 → 结算 → 结束。**只写一次** |
| **数值层** | 各子类的构造函数 | 伤害、半径、冷却、蓝耗、buff、debuff —— **只填数字** |
| **配置层** | `BP_PlayerBase` / `BP_Boss` 的 Class Defaults | 指向哪个技能类、蒙太奇、图标 |
| **表现层** | 蓝图 / 蒙太奇 / GameplayCue | 动作、特效、音效 |
| **规则层** | `MyGameplayTags.h` | 输入槽、冷却标签、状态标签 |

**一句话**：C++ 决定"怎么打、打多少"，蓝图决定"长什么样"。

---

## 二、文件地图（按"我要干什么"查）

### 技能类

| 文件 | 内容 | 什么时候需要动它 |
|---|---|---|
| `Source/My_Awaking_Game/Public/MyGameplayAbility.h` | 所有技能的父类 + 全部可调字段 + `FMyAbilityUIInfo` | 加"所有技能都要有"的新字段 |
| `Source/My_Awaking_Game/Private/MyGameplayAbility.cpp` | 统一流程、目标筛选、伤害施加、buff/debuff 施加、调试线 | 改"所有技能共同行为" |
| `Public/MyBasicAttackAbility.h` / `Private/.cpp` | 普攻（`Input.Attack`） | 改普攻数值 |
| `Public/MySharedAttackAbility.h` / `Private/.cpp` | 职业通用攻击（`Input.Skill.Shared`） | 改通用攻击数值 |
| `Public/MyUltimateAbility.h` / `Private/.cpp` | 大招（斩杀 + 队友伤害开关） | 改斩杀线 / 大招逻辑 |
| `Public/MyTalentAbility.h` | 天赋父类（只放公共默认值） | 一般不动 |
| `Public/MyTalentAbilities.h` / `Private/MyTalentAbilities.cpp` | 6 个元素天赋，**每个类只有构造函数填数字** | 加元素 / 改元素数值 |
| `Public/MyBossSkillAbility.h` / `Private/.cpp` | Boss 一阶段「加速死亡气息」 | 改 |
| `Public/MyBossSwampAbility.h` / `Private/.cpp` | Boss 二阶段「死亡沼泽」 | 改 |
| `Public/MyBossStrikeAbility.h` / `Private/.cpp` | Boss 三阶段「死亡凝视」 | 改 |
| `Public/MyBossMeleeAbility.h` / `Private/.cpp` | Boss 近战 | 改 |

### 支撑

| 文件 | 内容 |
|---|---|
| `Public/MyPlayerAbilitySystemComponent.h` / `Private/.cpp` | 按输入标签授予 / 激活 / 回收 / 查冷却（蓝图读不了 `DynamicAbilityTags`，所以必须在 C++） |
| `Public/MyPlayerBase.h` / `Private/.cpp` | 输入绑定、技能授予、属性初始化、UI 转发接口 |
| `Public/MyBossCharacter.h` / `Private/.cpp` | Boss 招式表、阶段血线、狂暴、180 秒气息、行为树驱动 |
| `Public/MyGameplayTags.h` / `Private/.cpp` | **全部原生标签**：输入槽 / 冷却 / 状态 / 事件 / Cue |
| `Public/PlayerAbilitySystemAttributeSet.h` / `Private/.cpp` | HP / MP / 攻击 / 防御 / 攻速 + 数值夹取（玩家不死也在这里） |
| `Public/ExecCalc_Damage.h` / `Private/.cpp` | **伤害公式**（唯一一份） |
| `Public/BossGroundZone.h` / `Private/.cpp` | Boss 的预警地面区域（死亡沼泽用） |
| `GE_*.h/.cpp` | 各类 GameplayEffect：伤害、冷却、增益、定身、减速、持续伤害、无视防御、属性初始化 |

### AI（Boss 才会用到）

| 文件 | 内容 |
|---|---|
| `Public/BTTask_BossCastSkill.h` | 行为树任务：让 Boss 放一个"当前可放"的招式 |
| `Public/BTTask_BossMelee.h` | 行为树任务：近距离普攻 |
| `Public/BTService_BossPhase.h` | 行为树服务：每 0.25 秒检查阶段 / 狂暴 / 放招保险丝 |

---

## 三、技能的生命周期

### 玩家链路（按键 → 出伤）

```
玩家按 E（举例）
  ↓
AMyPlayerBase::Input_TalentSkill()              MyPlayerBase.cpp
  ↓ 用标签 Input.Skill.Talent
UMyPlayerAbilitySystemComponent::TryActivateAbilityByInputTag()
  ↓ 在已授予的技能里找"带这个标签"的那个
UMyGameplayAbility::ActivateAbility()           MyGameplayAbility.cpp
  ├─ HasEnoughMana() 不够 → 屏幕上红字提示，直接结束，不进冷却
  ├─ PayManaCost()    扣蓝（蓝条 UI 会收到变化事件）
  ├─ ApplyCooldownEffect()  用 UGE_Cooldown + 本技能的 MyCooldownTags 挂冷却
  ├─ PlayMontageIfValid()   有蒙太奇就播，没有就跳过
  └─ HitDelay / 攻速 → 0 就立刻结算，否则定时器等
        ↓
UMyGameplayAbility::FinishHit()
  └─ ExecuteHit()                             子类可重写
        ├─ GatherTargets(半径, 是否打友方)    按半径 / 锥形 / 打全部或最近一个
        ├─ ApplyDamageToTarget()  → UGE_Damage → ExecCalc_Damage
        ├─ ApplySupportEffects()  自身增益 + 友方增益 + 友方回血
        ├─ ApplyTargetEffects()   目标减速 / 定身 / 持续伤害
        ├─ ExecuteHitCue()        有 Cue 标签就触发表现
        └─ DrawHitDebugLine()     调试线（可关）
        ↓
  ActionHoldTime 或 蒙太奇长度（取大）→ FinishAbility()
  ↓
EndAbility（摘掉 State.Ability.Activating，可以放下一个技能）
```

### Boss 链路（行为树 → 出招）

```
行为树 Tick
  ↓
BTTask_BossCastSkill / BTTask_BossMelee
  ↓
AMyBossCharacter::ActivateBestAvailableSkill()
  ├─ 已死 / 正在放招 / 没站定 → 返回 false（下一拍再试）
  ├─ 从"解锁阶段最高的招式"往下试
  ├─ 冷却没好的跳过（GetCooldownRemainingForInputTag 的内部版本）
  └─ 找到就激活 → 后续和玩家同一条 UMyGameplayAbility 流程
```

**Boss 不走输入标签**：它的技能是直接存 `FGameplayAbilitySpecHandle`，由 C++ 按招式表激活。所以给 Boss 加招**不需要碰输入系统**。

---

## 四、技能基类的全部可调字段（重点）

以下字段全在 `UMyGameplayAbility` 上，所有技能都有；**子类构造函数里赋值即可**。

### 1. 身份

| 字段 | 类型 | 说明 |
|---|---|---|
| `InputTag` | `FGameplayTag` | 占哪个输入槽。玩家技能必须填；Boss 技能可空 |
| `MyCooldownTags` | `FGameplayTagContainer` | 本技能专属冷却标签。**每个技能必须有自己的**，否则会互相锁 |

### 2. 表现（全部可空，空着不影响伤害）

| 字段 | 说明 |
|---|---|
| `Montage` | 技能动画。空 = 不播 |
| `HitCueTag` | 命中 Cue 标签（必须 `GameplayCue.` 开头才触发） |
| `Icon` | 技能图标，**必须是软引用** `TSoftObjectPtr<UTexture2D>` |
| `DisplayName` / `Description` | 技能栏名字 / 简介 |

### 3. 节奏

| 字段 | 默认 | 说明 |
|---|---|---|
| `HitDelay` | 0 | 按下到结算的延迟（秒）。有动画后调成命中帧时间 |
| `CooldownDuration` | 0 | 冷却秒数。0 = 不进冷却 |
| `ActionHoldTime` | 0 | 结算后还占多久；和蒙太奇长度取较大者。**无冷却技能靠它防连点** |
| `CooldownEffectClass` | `UGE_Cooldown` | 所有技能共用一条冷却 GE，时长走 SetByCaller |
| `CooldownSkipTags` | 空 | 身上带这些标签就不进冷却（Boss 狂暴用） |
| `EnragedCooldownScale` | 1.0 | 狂暴时冷却倍率（0.5 = 减半） |

> **攻速影响**：`HitDelay` 会除以释放者的 `AttackSpeed`。Boss 狂暴攻速 ×2 → 出招延迟减半。玩家攻速恒为 1。

### 4. 消耗

| 字段 | 说明 |
|---|---|
| `ManaCost` | 蓝耗。0 = 不耗蓝。**蓝不够 → 放不出来，也不进冷却** |

> 玩家每秒回蓝由 `AMyPlayerBase::ManaRegenPerSecond`（默认 5/秒）控制。

### 5. 伤害

| 字段 | 说明 |
|---|---|
| `DamageMultiplier` | 攻击力倍率。0 = 不乘攻击力 |
| `FlatDamage` | 固定伤害，**不乘攻击力**，且按公式**不吃防御减伤** |
| `DamageScale` | 整体伤害倍率（同时乘倍率和固定值），用来整体调平衡 |
| `bIgnoreDefense` | 本次伤害是否无视防御 |
| `DamageEffectClass` | 默认 `UGE_Damage`，一般不改 |

### 6. 目标选择

| 字段 | 默认 | 说明 |
|---|---|---|
| `HitRadius` | 200 | 以自己为中心的判定半径（厘米） |
| `bHitAllTargetsInRadius` | false | true = 打范围内全部；false = 只打最近一个 |
| `bUseForwardCone` | false | true = 只打正前方扇形（背后打不到） |
| `ForwardConeHalfAngle` | 45 | 扇形半角（度）。45 = 正前方 90° |
| `bCanHitAllies` | false | 是否打带 `State.Team.Ally` 的自己人 |

> ⚠️ **玩家身上就挂着 `State.Team.Ally`**（为了支持"队友"概念）。所以 **Boss 的每个技能都必须 `bCanHitAllies = true`**，否则打不到玩家。

### 7. 自身增益 / 友方增益 / 回血

| 字段 | 说明 |
|---|---|
| `SelfBuffEffectClass` / `SelfBuffEffectClass2` | 给自己的增益 GE（配 `GE_Buff` / `GE_BuffIgnoreDefense`） |
| `SelfBuffDuration` | 持续时间 |
| `SelfBuffAttackScale` | 攻击力倍率增量：0.5 = ×1.5，2.0 = ×3 |
| `SelfBuffDefenseFlat` / `SelfBuffDefenseScale` | 防御固定加成 / 防御倍率增量 |
| `SelfBuffMaxHealthScale` | 生命上限倍率增量 |
| `AllyBuffEffectClass` / `AllyBuffRadius` / `AllyBuffDuration` | 友方增益（范围含自己） |
| `AllyBuffAttackScale` / `AllyBuffDefenseFlat` / `AllyBuffDefenseScale` / `AllyBuffMaxHealthScale` | 友方增益数值 |
| `AllyHealPercentMaxHealth` | 按各自最大生命的百分比回血（0.05 = 5%） |

### 8. 目标减益 / 持续伤害

| 字段 | 说明 |
|---|---|
| `TargetDebuffEffectClass` | `GE_DebuffRoot`（定身）或 `GE_DebuffAttackSpeed`（减速） |
| `TargetDebuffDuration` | 持续时间 |
| `TargetDebuffAttackScale` | 攻速倍率增量：-0.5 = 攻速减半 |
| `TargetDoTEffectClass` | 持续伤害 GE（`GE_DamageOverTime` / `GE_BossAuraAccel`） |
| `TargetDoTDuration` | 持续秒数 |
| `TargetDoTFlatPerTick` | 每跳扣多少（填正数，内部转负） |

### 9. 调试

| 字段 | 默认 | 说明 |
|---|---|---|
| `bShowHitDebug` | true | 命中画线 + 黄点，正式版可关 |
| `HitDebugDrawTime` | 0.8 | 调试线显示时长 |

---

## 五、伤害公式（唯一一份）

文件：`Source/My_Awaking_Game/Private/ExecCalc_Damage.cpp`

```
减伤系数 Mitigation = 100 / (100 + 目标防御)        ← 无视防御时直接按 1
最终伤害 FinalDamage = max(1, 攻击 × 倍率 × Mitigation + 固定伤害)
```

| 情况 | 结果 |
|---|---|
| 玩家普攻：固定 100 | `0 × 1 + 100` = **100**，不吃防御 |
| 玩家通用攻击：倍率 1.2 | `攻击 × 1.2 × 减伤` |
| 玩家大招（未斩杀）：倍率 2.0 | `攻击 × 2.0 × 减伤` |
| 玩家大招（斩杀线内） | 直接把生命 Override 成 0，**不走公式、不吃防御** |
| Boss 近战：倍率 1.0 | `12 × 攻击 × 减伤` |
| Boss 凝视：固定 75 | **75**，不吃防御 |
| 金元素"无视防御"期间 | Mitigation = 1，所有伤害不打折 |

**两个容易误会的点**：

1. **固定伤害不吃防御**。`MyBossStrikeAbility` 的注释写的是"再按玩家防御结算一次减伤"，但按公式实际是**不打折**的。以公式为准。
2. **防御永远减不到 0**：防御 100 → 减 50%；防御 300 → 减 75%；防御再高也还有残余伤害。

---

## 六、现有技能数值总表

### 玩家

| 技能 | 输入槽 | 蓝耗 | 冷却 | 倍率 | 固定 | 半径 | 目标 | 特殊 |
|---|---|---|---|---|---|---|---|---|
| 普攻 | `Input.Attack` | 0 | 0 | 0 | **100** | 200 | 最近 1 个 | 动作占位 0.6 秒防连点 |
| 通用攻击 | `Input.Skill.Shared` | 10 | 5 | 1.2 | 0 | 450 | 全打 | — |
| 大招 | `Input.Skill.Ultimate` | 0 | 30 | 2.0 | 0 | 1500 | 全打 | 生命 ≤ 50% 直接斩杀；可选"打队友" |
| 金（天赋） | `Input.Skill.Talent` | 20 | 10 | 0 | 0 | — | — | 自身攻击 ×1.5 + 无视防御，5 秒 |
| 木（天赋） | 同上 | 25 | 20 | 0 | 150 | 1000 | 全打 | 自己+友方回 5% 血；敌攻速 ×0.5，5 秒 |
| 水（天赋） | 同上 | 25 | 20 | 2.0 | 0 | 1000 | 全打 | 定身 5 秒 |
| 火（天赋） | 同上 | 30 | 20 | 0 | 0 | — | — | 自身攻击 ×3，10 秒 |
| 土（天赋） | 同上 | 20 | 25 | 0 | 150 | 1000 | 全打 | 全队防御 +50（10 秒）；定身 10 秒；每秒 250 × 10 秒 |
| 全能（天赋） | 同上 | 35 | 20 | 1.5 | 0 | 1500 | 全打 | 全队攻/防/生命上限 ×2（10 秒）；定身 5 秒 |

> ⚠️ **平衡提示**：土属性理论总伤 = 150 + 250×10 = **2650**，而 Boss 只有 **2000** 血，一发就能带走。要么砍持续伤害，要么把 Boss 血量抬上去。

### Boss

| 招式 | 阶段 | 冷却 | 倍率 | 固定 | 半径 | 目标 | 特殊 |
|---|---|---|---|---|---|---|---|
| 近战 | 全程 | 0 | 1.0 | 0 | 250 | 最近 1 个 | 占位 0.8 秒 |
| 加速死亡气息 | 1 起 | 15 | 0 | 0 | 6000 | 全打 | 挂 `GE_BossAuraAccel`：5 秒内共掉 25% 最大生命 |
| 死亡沼泽 | 2 起 | 20 | 0 | 0 | 区域 350 | — | 玩家脚下 ±300 随机放区域，预警 1 秒，炸 50 固定伤害 |
| 死亡凝视 | 3 起 | 20 | 0 | **75** | 6000 | 最近 1 个 | 占位 0.6 秒 |

**Boss 基础属性**（`BP_Boss` Class Defaults）：生命 2000 / 攻击 12 / 防御 1；二阶段血线 1500；三阶段血线 800；50% 血狂暴（攻速 ×2）。

---

## 七、怎么改：场景化操作步骤

### 场景 1：只改数值（不编译，最快）

**C++ 路线**：改 `MyTalentAbilities.cpp` 里对应构造函数，然后重编译。

```cpp
UMyTalentAbility_Fire::UMyTalentAbility_Fire()
{
    ManaCost = 30.f;          // 想改成 20 就改这里
    CooldownDuration = 20.f;
    SelfBuffAttackScale = 2.0f;   // 2.0 = 攻击 ×3
    SelfBuffDuration = 10.f;
}
```

**蓝图路线（完全不碰 C++）**：新建蓝图子类，父类选 `MyTalentAbility_Fire`，在 Class Defaults 里改同样的字段。适合调平衡时反复试。

---

### 场景 2：加一个元素天赋（C++，约 20 行）

1. `MyTalentAbilities.h` 里照抄一段：

```cpp
UCLASS()
class MY_AWAKING_GAME_API UMyTalentAbility_Thunder : public UMyTalentAbility
{
    GENERATED_BODY()
public:
    UMyTalentAbility_Thunder();
};
```

2. `MyTalentAbilities.cpp` 里写构造函数，填数字。
3. `MyGameplayTags.h` 里加一条冷却标签（如果它要独立冷却）：

```cpp
MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Talent_Thunder);
```

4. `MyGameplayTags.cpp` 里定义（照现有写法）：`Cooldown.Talent.Thunder`
5. 构造函数里 `MyCooldownTags.AddTag(MyTags::Cooldown_Talent_Thunder.GetTag());`
6. 在觉醒流程蓝图里，把新类写进 `GameInstance.SelectedTalentAbilityClass` 的候选列表。

> 如果新天赋和已有某个元素"只是数字不同"，也可以直接在蓝图里建子类（见场景 1 蓝图路线），省一次编译。

---

### 场景 3：加一个"新机制"技能（要重写 `ExecuteHit`）

只有当默认的"按半径打伤害 + 挂效果"满足不了时才需要，比如：

- 弹道飞行 / 直线穿透
- 召唤物 / 分身
- 连招（多段判定）
- 地面区域（参考 `MyBossSwampAbility`）

做法：

1. 继承 `UMyGameplayAbility`（或 `UMyTalentAbility`）
2. 构造函数里填好基础字段（蓝耗、冷却、冷却标签、占位时间）
3. 重写：

```cpp
protected:
    virtual void ExecuteHit() override;
```

4. 在 `ExecuteHit` 里自己决定"打谁、怎么打"，但**伤害仍然建议走 `ApplyDamageToTarget()`**，这样伤害公式、日志、调试线都不丢。

**参考现成实现**：

| 需求 | 抄哪个 |
|---|---|
| 斩杀判定 | `UMyUltimateAbility::ExecuteHit` |
| 生成地面区域 | `UMyBossSwampAbility::ExecuteHit` + `ABossGroundZone` |
| 纯打伤害 | 不重写，直接用父类默认 |

---

### 场景 4：加第 5 个输入槽（跨层改动，别只改一处）

要动 5 个地方：

1. `MyGameplayTags.h/.cpp` 加标签：`Input.Skill.XXX`
2. `MyGameplayAbility` 子类构造函数里 `InputTag = MyTags::Input_Skill_XXX`
3. `AMyPlayerBase` 加一个 `TObjectPtr<UInputAction>` 字段
4. `AMyPlayerBase` 加一个输入回调，`SetupPlayerInputComponent` 里绑定，回调里调 `TryActivateAbilityByInputTag`
5. `BP_PlayerBase` 的 Class Defaults 指 InputAction 资产，蓝图里补 Input Mapping Context

---

### 场景 5：Boss 加一个新招式（不用编译）

1. 写一个 `UMyGameplayAbility` 的子类（C++ 或蓝图都行）
2. 在 `BP_Boss` 的 Class Defaults 找到 `PhaseAbilitySlots` 数组，加一项：

| 字段 | 填什么 |
|---|---|
| `AbilityClass` | 新技能类 |
| `UnlockPhase` | 1 / 2 / 3（从第几阶段解锁） |

3. 完成。`ActivateBestAvailableSkill()` 会自动按"阶段高的优先 + 冷却好了才放"挑。

**如果新招式需要新表现**：在 `BP_Boss` 里指蒙太奇 / Cue 即可，不用改行为树。

---

### 场景 6：改伤害公式

只改 `ExecCalc_Damage.cpp` 里这一行：

```cpp
const float FinalDamage = FMath::Max(1.f, Attack * Multiplier * Mitigation + FlatDamage);
```

改完所有技能、Boss、玩家同时生效。**不要在单个技能里另写一套伤害**，否则以后调平衡要改两处。

---

### 场景 7：改技能图标 / 名字 / 简介

优先改技能类 CDO 上的三个字段：

| 字段 | 注意 |
|---|---|
| `Icon` | **必须是软引用**；UMG 用「Set Brush from Soft Texture」加载 |
| `DisplayName` | 技能栏悬停标题 |
| `Description` | 悬停正文 |

UI 侧统一用 `Get Ability UI Info`（C++ 静态函数）一次取三样，**不要用「Get Class Defaults」**——那个节点读软引用会返回空，图标显示白块。

---

## 八、冷却与互斥（最容易出问题的地方）

### 为什么所有技能共用一个 `GE_Cooldown`

`UMyGameplayAbility::GetCooldownTags()` 被重写成返回**本技能自己的** `MyCooldownTags`。

- 引擎默认从"冷却 GE 的授予标签"取 → 每个技能都得配一个 GE
- 这里改成取技能自己的标签 → 一条 GE 服务所有技能，时长靠 `SetByCaller`（`Data.CooldownDuration`）传
- 好处：冷却只挡自己，不挡别人

### 冷却标签必须唯一

| 技能 | 标签 |
|---|---|
| 普攻 | `Cooldown.BasicAttack` |
| 通用攻击 | `Cooldown.Shared` |
| 天赋 | `Cooldown.Talent` |
| 大招 | `Cooldown.Ultimate` |
| Boss 近战 | `Cooldown.Boss.Melee` |
| Boss 气息 / 沼泽 / 凝视 | `Cooldown.Boss.Aura` / `.Swamp` / `.Strike` |

**新技能忘了加冷却标签** → 要么不进冷却，要么和别的技能抢 CD。

### 互斥怎么做的

`UMyGameplayAbility` 构造函数里统一加：

```
ActivationOwnedTags  += State.Ability.Activating
ActivationBlockedTags += State.Ability.Activating
```

所以"正在放技能时不能放另一个"是**父类一次性搞定**的，子类不用管。

### 无冷却技能怎么防连点

靠 `ActionHoldTime`（没有蒙太奇时）或**蒙太奇长度**（有蒙太奇时，取两者较大值）。普攻 0.6 秒、Boss 近战 0.8 秒就是这么来的。

---

## 九、Boss 专属机制

### 阶段

`AMyBossCharacter::GetCurrentPhase()`

| 阶段 | 条件 |
|---|---|
| 3 | 生命 ≤ `Phase3HealthThreshold`（默认 800） |
| 2 | 生命 ≤ `Phase2HealthThreshold`（默认 1500） |
| 1 | 其余 |

招式按 `UnlockPhase` 解锁，三阶段能用的最多。

### 狂暴

- 生命 ≤ `EnrageHealthPercent`（默认 0.5）自动触发
- 效果：攻速 ×2（`GE_BossEnrage`）+ 挂 `State.Boss.Enraged`
- 技能若配了 `CooldownSkipTags = State.Boss.Enraged` → 狂暴期间不进冷却
- `EnragedCooldownScale = 0.5` → 冷却减半

### 180 秒死亡气息

- Boss 出生后给玩家挂 `GE_DeathAura`（每 10 秒掉 1% 最大生命）
- 同时起 180 秒定时器（`DeathAuraTimeout`）
- 到点：默认只弹「体验结束」提示（`bExecutePlayerOnAuraTimeout = false`）；勾上才会真处决
- 查询窗口：`GetDeathAuraRemainingSeconds()` / `IsDeathAuraActive()`
- Boss 死亡时自动清掉气息（`ClearDeathAura`）

### 行为树怎么选招

| 节点 | 作用 |
|---|---|
| `BTService_BossPhase` | 每 0.25 秒检查阶段 / 狂暴；并带"保险丝"：在射程内直接调 `ActivateBestAvailableSkill()`，不依赖接线 |
| `BTTask_BossCastSkill` | 放一个可放招式 |
| `BTTask_BossMelee` | 近距离普攻 |

行为树资产在 `BP_Boss` 的 `BehaviorTreeAsset` 字段指过来。

---

## 十、地面区域（Boss 死亡沼泽）

`ABossGroundZone` 是独立 Actor：

```
技能 ExecuteHit()
  → 选落点（玩家脚下 ±RandomOffsetRadius）
  → SpawnActorDeferred（延迟生成，先 InitZone 再 FinishSpawning）
  → InitZone(半径, 预警秒数, 伤害, 施法者ASC, 等级)
  → 区域自己：亮预警 → 到点 Explode() → 半径内结算一次伤害 → 延 LingerTime 销毁
```

| 想改 | 去哪 |
|---|---|
| 爆炸半径 / 预警时间 / 伤害 | `MyBossSwampAbility` 的 `SwampRadius` / `WarningTime` / `SwampDamage` |
| 落点随机范围 | `RandomOffsetRadius` |
| 搜索玩家半径 | `TargetSearchRadius` |
| 区域外观（预警圈） | 建 `ABossGroundZone` 的蓝图子类，换半透明红色材质，指到 `ZoneClass` |

---

## 十一、调试手段

| 手段 | 看什么 |
|---|---|
| 日志 `[伤害]` | 每次伤害结算：谁打谁、攻击 / 倍率 / 固定 / 防御 / 最终伤害 |
| 日志 `[技能]` | 蓝量不足、释放失败 |
| 日志 `[大招]` | 队友伤害开关 + 命中目标数 |
| 日志 `[Boss]` | 沼泽落点、放招失败（每 2 秒最多一行，防刷屏） |
| `bShowHitDebug` | 场景里画"自己 → 目标"的线和黄点 |
| 屏幕上红字 | 蓝不够时的即时提示（1.5 秒） |
| `GetCooldownRemainingForInputTag` | 蓝图里查某个槽还剩多少冷却 |
| `GetAbilityClassForInputTag` | 查某个槽现在装的是哪个技能类 |

---

## 十二、常见坑清单

| 坑 | 现象 | 解决 |
|---|---|---|
| 新技能没配冷却标签 | 不进冷却 / 和别的技能互相锁 | 在 `MyCooldownTags` 里加唯一标签 |
| 冷却标签重复 | 放 A 技能导致 B 技能也进冷却 | 每个技能一条独立标签 |
| Boss 技能忘开 `bCanHitAllies` | Boss 打不到玩家 | 玩家带 `State.Team.Ally`，Boss 必须置 true |
| 图标用硬引用 | 技能栏图标白块 | 用软引用 + 「Set Brush from Soft Texture」 |
| 用「Get Class Defaults」读图标 | 返回空 | 用 `Get Ability UI Info` |
| 加技能忘了在 BP 里指类 | 按了没反应 | `BP_PlayerBase` Class Defaults 指到对应槽 |
| 换天赋没回收旧技能 | 一次按键放两个技能 | 走 `GrantTalentAbility` / `GrantClassAbility`（内部会先清旧） |
| 无冷却技能连点 | 一秒放十次 | 调 `ActionHoldTime` 或配蒙太奇 |
| 蒙太奇带根运动 | 一放技能人就滑走 | 用 `_IP` 结尾的原地动作 |
| 技能实例策略 | 冷却/状态跨角色串了 | 保持 `InstancedPerActor`（父类已设） |
| 改完 C++ 没编译 | 数值没生效 | 改 `.cpp` 必须重编译；改蓝图默认值不用 |
| 固定伤害以为吃防御 | 数值对不上 | 固定伤害**不打折**，以 `ExecCalc_Damage` 为准 |

---

## 十三、改完技能的自检清单

- [ ] 蓝够 → 能放；蓝不够 → 放不出来且**不进冷却**
- [ ] 冷却只挡自己，不影响其他技能
- [ ] 技能栏图标 / 名字 / 冷却转圈都对
- [ ] 打得到该打的（敌人 / 可选队友），打不到不该打的
- [ ] 日志 `[伤害]` 里的攻击 / 倍率 / 防御 / 最终伤害符合预期
- [ ] 有蒙太奇时，结算时机和命中帧对得上
- [ ] 无冷却技能按住不放，不会每帧连发
- [ ] Boss 招式：对应阶段才开始用、冷却正常、狂暴后节奏变快
- [ ] 玩家被大招斩杀时不会真的死（生命被夹在 1）

---

## 十四、代码位置速查（精确到行号）

> 行号会随着你以后改代码而漂移，这里给的是"现在这一版"的位置。找函数名比找行号更可靠。

### 技能流程（`Private/MyGameplayAbility.cpp`）

| 行 | 函数 | 想改什么就动这里 |
|---|---|---|
| 36 | `GetAbilityUIInfo` | UI 取图标 / 名字 / 简介的唯一入口 |
| 59 | `GetCooldownTags` | 冷却标签从哪来（全技能共用一条冷却 GE 的关键） |
| 71 | `ActivateAbility` | 扣蓝顺序、冷却时机、蒙太奇、命中延迟 — **所有技能共用** |
| 115 | `FinishHit` | 结算 → 动作占位 → 结束的中间站 |
| 134 | `FinishAbility` | 真正 `EndAbility` |
| 140 | `GetActionLockTime` | 蒙太奇长度与 `ActionHoldTime` 取大（防连点） |
| 151 | `EndAbility` | 清定时器（防止技能结束还补一刀） |
| 179 | `ExecuteHit` | **默认交互：打伤害 + 挂增益/减益/持续伤害** |
| 222 | `HasEnoughMana` | 蓝量判定 |
| 240 | `PayManaCost` | 扣蓝（走 ASC，蓝条 UI 能收到事件） |
| 258 | `ApplyDamageToTarget` | 三个 SetByCaller 通道：倍率 / 固定 / 无视防御 |
| 295 | `GatherTargets` | 半径筛选、锥形筛选、友方筛选 |
| 342 | `GatherAllies` | 友方收集（一定包含自己） |
| 389 | `ApplySupportEffects` | 自身增益 + 友方增益 + 友方回血 |
| 438 | `ApplyTargetEffects` | 给每个命中目标挂减速 / 定身 / 持续伤害 |
| 489 | `ApplyBuffToTarget` | 单个目标挂增益 GE 的通用函数 |
| 523 | `HealTargetByMaxHealthPercent` | 按目标最大生命百分比回血 |
| 552 | `IsWithinForwardCone` | 正前方扇形判定 |
| 577 | `FindClosestTarget` | 只打最近一个时的目标选择 |
| 603 | `IsAllyTarget` | 靠 `State.Team.Ally` 判断是不是自己人 |
| 619 | `ExecuteHitCue` | 触发命中 Cue |
| 631 | `DrawHitDebugLine` | 调试线 |
| 653 | `PlayMontageIfValid` | 播蒙太奇 |
| 677 | `GetOwnerAttackSpeed` | 攻速（Boss 狂暴会让延迟减半） |
| 695 | `ApplyCooldownEffect` | 挂冷却 GE（时长走 SetByCaller） |

### 玩家侧（`Private/MyPlayerBase.cpp`）

| 行 | 函数 | 作用 |
|---|---|---|
| 83 | `RegenerateMana` | 每秒回蓝 |
| 101 | `UpdateRootState` | 被定身时锁移动 |
| 218 | `GrantDefaultAbilities` | 授予普攻 / 通用攻击 / 大招 |
| 239 | `GrantTalentAbility` | 换天赋（先清旧的再给新的） |
| 256 | `GrantTalentAbilityFromGameInstance` | 从 GameInstance 读"玩家选了哪个元素" |
| 268 | `GrantClassAbility` | 换职业通用技能 |
| 284 | `GrantClassAbilityFromGameInstance` | 从 GameInstance 读"职业" |
| 296 | `InitAttributesFromGameInstance` | 用觉醒结果初始化 HP / MP / 攻击 / 防御 |
| 347 | `SetupPlayerInputComponent` | 四个输入槽的绑定表 |
| 377 / 385 / 393 / 401 | `Input_Attack` / `Input_SharedSkill` / `Input_TalentSkill` / `Input_Ultimate` | 四个按键回调，各自转成输入标签 |
| 408 | `RequestUltimate_Implementation` | 大招前的"是否打队友"确认 UI |
| 414 | `ActivateUltimate` | 确认后真正放 |
| 443 | `NotifyFatalDamage` | 玩家受到的致死伤害转为"体验失败"事件，不真死 |
| 520 / 525 | `GetCooldownRemainingForInputTag` / `GetCooldownPercentForInputTag` | 技能栏转圈用 |

### Boss 侧（`Private/MyBossCharacter.cpp`）

| 行 | 函数 | 作用 |
|---|---|---|
| 117 | `BeginPlay` | 初始化属性、授予招式、起行为树 |
| 205 | `UpdateFacing` | 站定时自动转向玩家（`FaceTarget`） |
| 263 | `InitAttributes` | Boss 的 HP / 攻击 / 防御从哪来 |
| 295 | `GrantBossAbilities` | 按 `PhaseAbilitySlots` 授招 |
| 339 | `StartBossBehaviorTree` | 跑行为树 |
| 365 | `ActivateMeleeAbility` | 行为树调用的近战入口 |
| 393 | `GetCurrentPhase` | 阶段判定（血线） |
| 411 | `ActivateBestAvailableSkill` | **选招核心**：高阶段优先 + 冷却好了才放 |
| 516 / 553 | `BeginAttackFacing` / `EndAttackFacing` | 出招期间允许转身 / 恢复站定 |
| 652 | `ApplyEnrage` | 50% 血狂暴：攻速 ×2 + 挂标签 |
| 694 | `HandleHealthChanged` | 阶段 / 狂暴 / 死亡都在这条回调里分流 |
| 769 | `HandleDeath` | 死亡：清气息、停行为树、发事件 |
| 803 / 824 | `TryAttachDeathAura` / `ApplyDeathAuraToTarget` | 180 秒死亡气息 |
| 861 | `OnDeathAuraTimeout` | 气息到点（默认只弹提示，不处决） |
| 897 / 914 / 919 | `GetDeathAuraRemainingSeconds` / `IsDeathAuraActive` / `ClearDeathAura` | 给 UI 查剩余时间 / 清气息 |

### 数值所在的构造函数

| 文件 | 行 | 类 |
|---|---|---|
| `Private/MyBasicAttackAbility.cpp` | 5 | 普攻 |
| `Private/MySharedAttackAbility.cpp` | 5 | 职业通用攻击 |
| `Private/MyTalentAbilities.cpp` | 19 / 33 / 55 / 69 / 82 / 110 | 金 / 木 / 水 / 火 / 土 / 全能 |
| `Private/MyBossMeleeAbility.cpp` | 5 | Boss 近战 |
| `Private/MyBossSkillAbility.cpp` | 6 | 加速死亡气息 |
| `Private/MyBossSwampAbility.cpp` | 8 | 死亡沼泽 |
| `Private/MyBossStrikeAbility.cpp` | 5 | 死亡凝视 |

### 重写了 `ExecuteHit` 的两个技能（要学"特殊逻辑"就看这里）

| 文件 | 行 | 做了什么 |
|---|---|---|
| `Private/MyUltimateAbility.cpp` | 24 | 半血以下 `ApplyModToAttribute(Health, Override, 0)` 斩杀（第 53 行） |
| `Private/MyBossSwampAbility.cpp` | 29 | 生成 `ABossGroundZone` 地面区域 |

---

## 十五、附录：常用标签速查

| 分类 | 标签 |
|---|---|
| 输入槽 | `Input.Attack` / `Input.Skill.Shared` / `Input.Skill.Talent` / `Input.Skill.Ultimate` |
| 玩家冷却 | `Cooldown.BasicAttack` / `.Shared` / `.Talent` / `.Ultimate` |
| Boss 冷却 | `Cooldown.Boss.Melee` / `.Aura` / `.Swamp` / `.Strike` / `.Skill` |
| 状态 | `State.Ability.Activating` / `State.Team.Ally` / `State.Character.Enemy` / `State.OutOfCombat` |
| 减益 | `State.Debuff.Rooted` / `State.Debuff.DeathAura` |
| 增益 | `State.Buff.IgnoreDefense` / `State.Boss.Enraged` |
| 数据通道 | `Data.DamageMultiplier` / `Data.FlatDamage` / `Data.IgnoreDefense` / `Data.Duration` / `Data.CooldownDuration` |
| Cue | `GameplayCue.Combat.Hit` / `GameplayCue.Ultimate.Execute`（必须以 `GameplayCue.` 开头） |

---

## 十六、一句话总览

- **改数字** → 对应技能的构造函数（或蓝图子类默认值）
- **加技能** → 新子类 + 新冷却标签 + 在 BP / GameInstance 里指过去
- **改规则** → 父类 `MyGameplayAbility.cpp`（影响所有技能）或 `ExecCalc_Damage.cpp`（影响所有伤害）
- **加 Boss 招式** → `BP_Boss` 的 `PhaseAbilitySlots` 数组，不编译
- **改表现** → 蒙太奇 / Cue / 图标，全在资产侧
