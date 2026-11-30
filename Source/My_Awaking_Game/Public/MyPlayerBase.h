// 玩家角色的 C++ 基底。
// 分工：GAS 组件、输入绑定、技能授予、属性广播全部在这里（C++）；
//       蓝图 BP_PlayerBase 只负责「把动画/特效/输入这些资产指过来」。
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "AttributeSet.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "MyInventoryTypes.h"
#include "MyProgressionSubsystem.h"
#include "MyProgressionTypes.h"
#include "MyPlayerBase.generated.h"

class UMyPlayerAbilitySystemComponent;
class UPlayerAbilitySystemAttributeSet;
class UMyGameplayAbility;
class UGameplayEffect;
class UInputAction;
class UInputComponent;
class UAnimMontage;
class UMyInventorySubsystem;
struct FOnAttributeChangeData;

/** 属性变化广播：给 UMG（血条 / 蓝条）用，蓝图可 Bind，不用每帧轮询 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMyAttributeChanged, FGameplayAttribute, Attribute, float, OldValue, float, NewValue);

UCLASS()
class MY_AWAKING_GAME_API AMyPlayerBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMyPlayerBase();

	// 重写 GAS 接口，方便其他地方拿到 ASC
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// ===== GAS 组件：C++ 构造函数里已经建好，蓝图里不要再加一份 =====
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	UMyPlayerAbilitySystemComponent* AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	UPlayerAbilitySystemAttributeSet* AttributeSet;

	// ===== 输入资产：在 BP_PlayerBase 的 Class Defaults 里指过来 =====
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> BasicAttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SharedSkillAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> TalentSkillAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> UltimateAction;

	// ===== 技能类：在 Class Defaults 里指过来；留空则不授予 =====
	UPROPERTY(EditDefaultsOnly, Category = "GAS|Abilities")
	TSubclassOf<UMyGameplayAbility> BasicAttackAbilityClass;

	UPROPERTY(EditDefaultsOnly, Category = "GAS|Abilities")
	TSubclassOf<UMyGameplayAbility> SharedAttackAbilityClass;

	UPROPERTY(EditDefaultsOnly, Category = "GAS|Abilities")
	TSubclassOf<UMyGameplayAbility> UltimateAbilityClass;

	// ===== 大招解锁门槛 =====
	// 大境界到 UltimateUnlockRealm 且阶数到 UltimateUnlockStage 时才授予大招。
	// 没授予 = 技能栏查不到 = 界面上不出现，也不怕手滑按出来。
	// 改数值不用重新编译：在 BP_PlayerBase 的 Class Defaults 里改就行。

	/** 解锁大招所需大境界（0 起，对应 DT_Realm_Default 的 RealmIndex）。默认天耀级 */
	UPROPERTY(EditDefaultsOnly, Category = "GAS|Abilities", meta = (ClampMin = "0"))
	int32 UltimateUnlockRealm = 3;

	/** 解锁大招所需阶数（1~11）。默认一阶 */
	UPROPERTY(EditDefaultsOnly, Category = "GAS|Abilities", meta = (ClampMin = "1"))
	int32 UltimateUnlockStage = 1;

	/** 觉醒后授予天赋技能；会自动先回收上一次的，防止"按一次键触发两个技能" */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	void GrantTalentAbility(TSubclassOf<UMyGameplayAbility> TalentAbilityClass);

	/**
	 * 授予 / 替换"职业通用攻击技能"（占用 Input.Skill.Shared 这个槽）。
	 * 战士 / 元素师 / 御兽师各自那套通用攻击就靠它换。
	 * 传空 = 什么都不做：保留 BP_PlayerBase 上配的默认通用攻击（没走选职业流程时的兜底）。
	 * 会自动先回收该槽上的旧技能，防止"一次按键触发两个技能"。
	 */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	void GrantClassAbility(TSubclassOf<UMyGameplayAbility> ClassAbilityClass);

	// ===== 属性初始化：把 GameInstance 里算好的最终属性灌进 AttributeSet =====
	/** 用哪个 GE 初始化属性；构造函数里已默认为 C++ 的 GE_InitAttributes_FromGameInstance，一般不用改 */
	UPROPERTY(EditDefaultsOnly, Category = "GAS|Attributes")
	TSubclassOf<UGameplayEffect> InitAttributesEffectClass;

	/** BeginPlay 会自动调一次；以后想手动重灌（例如读档后）也可以直接调 */
	UFUNCTION(BlueprintCallable, Category = "GAS|Attributes")
	void InitAttributesFromGameInstance();

	/** 属性变化广播（UMG 血条 / 蓝条 Bind 这个）*/
	UPROPERTY(BlueprintAssignable, Category = "GAS|Attributes")
	FOnMyAttributeChanged OnAttributeChanged;

	/** 每秒自动回蓝（点）。0 = 不回蓝 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Attributes", meta = (ClampMin = "0.0"))
	float ManaRegenPerSecond = 5.f;

	// ===== 受击表现（纯资产驱动：代码只负责"掉血就播"，动作在 BP 里指）=====
	/**
	 * 受击蒙太奇。在 BP_PlayerBase（或职业子类）的 Class Defaults 里指过来；
	 * 留空 = 不做受击动作，其他逻辑照常跑。
	 * 建议用 _IP 结尾的原地动作，否则带根运动的动作会把人推走。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "表现|受击")
	TObjectPtr<UAnimMontage> HitReactMontage;

	/** 两次受击动作的最小间隔（秒）：被连打时别每一下都重开动画。0 = 每下都播 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "表现|受击", meta = (ClampMin = "0.0"))
	float HitReactCooldown = 0.4f;

	/**
	 * 单次掉血超过"最大生命的这个比例"才播受击动作。
	 * 用来过滤死亡气息这类"每秒掉一点点"的持续伤害：0.01 = 1%，气息 0.1%/秒 就会被忽略，
	 * 而 Boss 的 50 / 75 点直伤（2000 血时约 2.5% / 3.75%）照常播。0 = 任何掉血都播。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "表现|受击", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HitReactMinDamagePercent = 0.01f;

	/** 正在放技能时不播受击（否则受击会盖掉技能蒙太奇，技能永远放不完） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "表现|受击")
	bool bSkipHitReactWhileCasting = true;

	/**
	 * 播一次受击动作。掉血时自动调；也可以在蓝图里手动调，方便单独测动画。
	 * 会盖掉当前正在播的蒙太奇（被打断的感觉），播完自动回到 AnimBP 的状态机。
	 */
	UFUNCTION(BlueprintCallable, Category = "表现|受击")
	void PlayHitReact();

	// ===== 属性读取（给 UMG 用）=====
	UFUNCTION(BlueprintPure, Category = "GAS|Attributes")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category = "GAS|Attributes")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "GAS|Attributes")
	float GetMana() const;

	UFUNCTION(BlueprintPure, Category = "GAS|Attributes")
	float GetMaxMana() const;

	UFUNCTION(BlueprintPure, Category = "GAS|Attributes")
	float GetAttack() const;

	UFUNCTION(BlueprintPure, Category = "GAS|Attributes")
	float GetDefense() const;

	/**
	 * 血量占上限的比例（0~1）。血条的 Percent 直接接这个，不用在蓝图里做除法。
	 * 上限是 0 时返回 0（属性还没初始化的时候就是 0，蓝图里除会除出 NaN 把血条整白）。
	 */
	UFUNCTION(BlueprintPure, Category = "GAS|Attributes")
	float GetHealthPercent() const;

	/** 蓝量占上限的比例（0~1），同上 */
	UFUNCTION(BlueprintPure, Category = "GAS|Attributes")
	float GetManaPercent() const;

	// ===== 成长 / 背包转发（UI 只跟玩家打交道就行，不用自己去拿子系统）=====
	//
	// 数据本身存在 GameInstance 子系统里（切关卡不会丢），这里只是薄薄一层转发。
	// 为什么留这层：UMG 里最方便拿到的对象就是玩家，少一次"Get Game Instance → Get Subsystem"。

	/** 唯一加经验入口（转发给 Progression 子系统）；Amount <= 0 静默返回 */
	UFUNCTION(BlueprintCallable, Category = "成长")
	int32 AddExperience(int32 Amount);

	/** 等级快照（转发给 Progression 子系统） */
	UFUNCTION(BlueprintPure, Category = "成长")
	FMyLevelInfo GetLevelInfo() const;

	/** 背包 25 格快照（转发给 Inventory 子系统） */
	UFUNCTION(BlueprintPure, Category = "背包")
	TArray<FMyItemStack> GetInventorySnapshot() const;

	/** 升级广播：也是转发（子系统在，就在 BeginPlay 里绑上） */
	UPROPERTY(BlueprintAssignable, Category = "成长")
	FOnMyProgressionLevelChanged OnLevelChanged;

	/**
	 * 调试用：秒掉场上所有怪和 Boss。
	 * 用法有两种：
	 *   1. 游戏里按 `~` 打开控制台，输入 KillAllEnemies 回车
	 *   2. 蓝图里随便绑个键，调用这个函数（BlueprintCallable）
	 * 走的是正常的"血量归 0"流程，所以击杀计数、结算、掉落都会照常触发。
	 */
	UFUNCTION(Exec, BlueprintCallable, Category = "调试")
	void KillAllEnemies();

	/**
	 * 调试用：加龙币。
	 * 控制台输入：DebugAddGold 1000
	 */
	UFUNCTION(Exec, BlueprintCallable, Category = "调试")
	void DebugAddGold(int32 Amount);

	/**
	 * 调试用：加学院积分。
	 * 控制台输入：DebugAddPoints 100
	 */
	UFUNCTION(Exec, BlueprintCallable, Category = "调试")
	void DebugAddPoints(int32 Amount);

	// ===== 技能栏 UI 用的查询（转发给 ASC，UI 直接问玩家就行，不用自己 Cast ASC）=====
	//
	// 为什么要多加这一层转发：UMG 里能直接拿到的只有「玩家」这个对象，
	//   拿「玩家的 ASC」还得先 Cast 到 UMyPlayerAbilitySystemComponent。
	//   这一层包一下，UI 侧就只跟玩家打交道，跟血条那套写法保持一致。

	/** 按输入槽取当前装的技能类（UI 用它读 CDO 上的图标 / 名字 / 简介）；该槽没技能返回 nullptr */
	UFUNCTION(BlueprintPure, Category = "GAS|UI")
	TSubclassOf<UMyGameplayAbility> GetAbilityClassForInputTag(FGameplayTag InputTag) const;

	/** 按输入槽查冷却还剩几秒；0 = 没在冷却 */
	UFUNCTION(BlueprintPure, Category = "GAS|UI")
	float GetCooldownRemainingForInputTag(FGameplayTag InputTag) const;

	/** 按输入槽查冷却进度 0~1（1 = 刚按下，0 = 已就绪）；除零保护已做 */
	UFUNCTION(BlueprintPure, Category = "GAS|UI")
	float GetCooldownPercentForInputTag(FGameplayTag InputTag) const;

	// ===== 大招：队友伤害确认窗口 =====
	/**
	 * 按下大招键时走这里。
	 * C++ 默认实现 = 直接放（不带队友伤害），所以蓝图不改也能正常玩；
	 * 想弹确认窗口，就在 BP_PlayerBase 里覆写这个事件（Native Event -> Request Ultimate）。
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GAS|Abilities")
	void RequestUltimate();
	virtual void RequestUltimate_Implementation();

	/**
	 * 真正释放大招。
	 * bIncludeAllies = 本次是否把「带 State.Team.Ally 标签的队友」一起纳入目标。
	 * 只对这一次生效，放完自动清掉。
	 */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	void ActivateUltimate(bool bIncludeAllies);

	/** 取出并清空「本次大招是否带队友伤害」的标记（UMyUltimateAbility 结算时调用，外部不用管） */
	bool ConsumeUltimateIncludeAllies();

	// ===== 玩家不死 / 提前结束 =====
	/**
	 * 受到「本来会致死」的伤害时触发（血量被夹在 1，所以不会真死）。
	 * 由 AttributeSet 在 PreAttributeChange 里调，不用手动调。
	 * 蓝图里实现这个事件 = 弹 W_ExperienceEnd 的提前结束提示；
	 * 不实现也不会崩，只是没有提示（玩家照样以 1 血继续打）。
	 *
	 * 是否"还在 180 秒窗口内"由蓝图自己判断：
	 *   用 Boss 节点 Get Death Aura Remaining Seconds > 0 就知道窗口还在。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Flow")
	void OnPlayerFatalDamage();

	/** 内部用：AttributeSet 发现致命伤害时调这里，做去重 + 延迟一帧再通知蓝图 */
	void NotifyFatalDamage();

	/** 这一次「1 血危机」是不是已经通知过了（用于蓝图判断要不要再弹窗） */
	UFUNCTION(BlueprintPure, Category = "Player|Flow")
	bool HasNotifiedFatalDamage() const { return bFatalDamageNotified; }

	// ===== 真正死亡（大考 / 学府战斗中）=====
	/**
	 * 血量真的归 0 时触发一次（只触发一次，死了不会重复）。
	 *
	 * 和 OnPlayerFatalDamage 的区别：
	 *   OnPlayerFatalDamage = 体验阶段「本该死了，但被锁在 1 血」，玩家还活着；
	 *   OnPlayerDied        = 大考 / 学府阶段「真的死了」，血是 0、输入已禁用。
	 *
	 * 哪些阶段允许真死由 ShouldSurviveFatalDamage() 决定（体验阶段自动锁 1 血）。
	 * 蓝图里在这里做：结算（Finish Run）→ 弹成绩 / 选学府界面。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Flow")
	void OnPlayerDied();

	/** 蓝图用：是不是已经死了（挡输入、避免重复结算都靠它） */
	UFUNCTION(BlueprintPure, Category = "Player|Flow")
	bool IsPlayerDead() const { return bPlayerDead; }

	/**
	 * 当前阶段要不要「锁 1 血不死」：
	 *   体验阶段 = true（保持原来的"玩家不死"）
	 *   大考 / 学府 = false（允许真正死亡，触发 OnPlayerDied）
	 * 由 AttributeSet 在血量归 0 时调用。
	 */
	bool ShouldSurviveFatalDamage() const;

	/** 内部用：血量归 0 时收尾（停输入、停移动、只触发一次 OnPlayerDied） */
	void HandlePlayerDeath();

protected:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	/** 销毁时解绑子系统广播，避免野指针 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// ===== 输入回调 =====
	void Input_Attack();
	void Input_SharedSkill();
	void Input_TalentSkill();
	void Input_Ultimate();

private:
	/** ASC 的属性变化回调 -> 转成蓝图能 Bind 的广播 */
	void OnAttributeValueChanged(const FOnAttributeChangeData& Data);

	/** 上一次播受击动作的时间（配合 HitReactCooldown 限频），-100 保证第一次必播 */
	float LastHitReactTime = -100.f;

	/** 每秒回蓝的定时器 */
	FTimerHandle ManaRegenTimerHandle;

	/** 当前是不是被禁锢（只用来判断"状态刚变化"，避免每帧反复切移动模式） */
	bool bIsRooted = false;

	/** 每秒回一次蓝（定时器回调） */
	void RegenerateMana();

	/** 检测 State.Debuff.Rooted：有就锁移动，没了就恢复 */
	void UpdateRootState();

	/** 「本次大招是否带队友伤害」的临时标记：按下大招时写入，结算时取走并清空 */
	bool bPendingUltimateIncludeAllies = false;

	/**
	 * 「1 血危机」只通知一次：
	 *   在 1 血状态下被连打，每一下都会进致命判定，但只弹一次提示；
	 *   等血量回上去（超过上限的一半）再重置，下次再被打到 0 才会重新提示。
	 */
	bool bFatalDamageNotified = false;

	/** 已经真正死亡（大考 / 学府阶段血量归 0）：只触发一次 OnPlayerDied */
	bool bPlayerDead = false;

	/** 正在把血量补回 1：防止 SetNumericAttributeBase 触发回调后递归 */
	bool bRestoringHealth = false;

	/** 延迟一帧再真正通知蓝图：避免在属性结算过程中创建 UMG */
	void BroadcastFatalDamage();

	void BindAttributeDelegates();

	/** 取成长子系统（可能为空：子系统没建 / GameInstance 不匹配） */
	UMyProgressionSubsystem* GetProgressionSubsystem() const;

	/** 取背包子系统（可能为空） */
	UMyInventorySubsystem* GetInventorySubsystem() const;

	/** 子系统升级 -> 转成玩家的 OnLevelChanged 广播 */
	UFUNCTION()
	void HandleProgressionLevelChanged(const FMyLevelInfo& LevelInfo);

	/** 读档后：把存档里的位置 / 当前血蓝盖回身上（bPendingRestore = true 时才做；做完自动清标记） */
	void ApplyPendingRestore();

	/** 授予普攻 / 通用攻击 / 大招这三个固定技能（类写在 Class Defaults 里） */
	void GrantDefaultAbilities();

	/** 当前境界阶数是否已经达到大招解锁条件 */
	bool IsUltimateUnlocked() const;

	/** 试着授予大招：没配技能类 / 已授予 / 等级不够都会直接返回（可重复调用） */
	void TryGrantUltimate();

	/** 从 GameInstance 读觉醒定下来的天赋技能类并授予；没觉醒过就什么都不做 */
	void GrantTalentAbilityFromGameInstance();

	/** 从 GameInstance 读选的职业对应的通用攻击技能类并授予；没选职业就保留默认的 */
	void GrantClassAbilityFromGameInstance();
};
