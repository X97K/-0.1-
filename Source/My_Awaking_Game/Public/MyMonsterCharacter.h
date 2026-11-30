// 杂兵：和 Boss 完全独立的一套（**不继承 AMyBossCharacter**）。
//
// 只保留四件事：
//   1. 有 ASC + 属性集 -> 玩家技能打得掉血
//   2. 会追玩家、站定出招
//   3. 会死，死后告诉考核子系统 +1 击杀
//   4. 头顶血条要读的 GetHealthPercent
//
// 故意不做：阶段、狂暴、死亡气息、禁锢、Boss 血条登记。
// 这些是 Boss 专属玩法，怪不需要，也就不从 Boss 那边继承过来。
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySpecHandle.h"
#include "MyMonsterCharacter.generated.h"

class UAbilitySystemComponent;
class UPlayerAbilitySystemAttributeSet;
class UMyGameplayAbility;
class UBehaviorTree;
class UAnimMontage;
struct FOnAttributeChangeData;

UCLASS()
class MY_AWAKING_GAME_API AMyMonsterCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMyMonsterCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override
	{
		return AbilitySystemComponent;
	}

	// ===== 组件 =====

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "怪物|GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "怪物|GAS")
	TObjectPtr<UPlayerAbilitySystemAttributeSet> AttributeSet;

	// ===== 数值（在 BP_Monster 的 Class Defaults 里改，子蓝图再各自覆盖）=====

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|属性", meta = (ClampMin = "1.0"))
	float MaxHealthValue = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|属性")
	float AttackValue = 8.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|属性")
	float DefenseValue = 0.f;

	// ===== 行为 =====

	/** 近战技能：默认复用现成的近战技能类；想换招式就在 BP_Monster 里改这一项 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|技能")
	TSubclassOf<UMyGameplayAbility> MeleeAbilityClass;

	/** 进这个距离就算"够得着"，可以出手（大约等于武器长度 + 一点余量） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|AI", meta = (ClampMin = "0.0"))
	float AttackRange = 220.f;

	/** 行为树资产：指向 BT_Monster */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	/** 黑板里"目标"的键名，要和 BB_Monster 里那个 Object 键一致 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|AI")
	FName BlackboardTargetKeyName = TEXT("TargetActor");

	/** 黑板里"死了"的布尔键名，要和 BB_Monster 里那个 Bool 键一致（Decortor 靠它停手） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|AI")
	FName BlackboardDeadKeyName = TEXT("bIsDead");

	/** 警戒半径：玩家超出这个水平距离就不再追击（<= 0 表示不限距离，保持全图追） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|AI")
	float DetectRadius = 3000.f;

	/** 黑板里"到目标的水平距离"的浮点键名，要和 BB_Monster 里的 Float 键一致 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|AI")
	FName BlackboardDistanceKeyName = TEXT("DistanceToTarget");

	/** 黑板里"玩家在警戒范围内"的布尔键名，要和 BB_Monster 里的 Bool 键一致（行为树装饰器靠它决定追不追） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|AI")
	FName BlackboardInRangeKeyName = TEXT("bInChaseRange");

	/** 打哪个玩家（单机永远 0） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|AI")
	int32 TargetPlayerIndex = 0;

	/** 普通攻击动作：留空就不播（伤害仍由近战技能结算，这里只管表现） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|表现")
	TObjectPtr<UAnimMontage> AttackMontage;

	/** 受击动作：留空就不播 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|表现")
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "怪物|表现", meta = (ClampMin = "0.0"))
	float HitReactCooldown = 0.4f;

	/** 死亡钩子（倒地动画 / 特效 / 挖尸）：只做表现，数值和计数 C++ 已经处理完 */
	UFUNCTION(BlueprintImplementableEvent, Category = "怪物|死亡")
	void OnMonsterDied();

	// ===== 给蓝图 / 行为树读 =====

	UFUNCTION(BlueprintPure, Category = "怪物|属性")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category = "怪物|属性")
	float GetMaxHealth() const;

	/** 血条用这个：0~1，满血 1.0 */
	UFUNCTION(BlueprintPure, Category = "怪物|属性")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "怪物|死亡")
	bool IsDead() const
	{
		return bIsDead;
	}

	/** 当前目标：单机直接找 0 号玩家 */
	UFUNCTION(BlueprintPure, Category = "怪物|AI")
	AActor* GetTargetActor() const;

	/** 目标在不在攻击距离内（BT 的近战任务用它判断该打还是该追） */
	UFUNCTION(BlueprintPure, Category = "怪物|AI")
	bool IsTargetInAttackRange() const;

	/** 站定出招：没站住 / 死了 / 技能还在冷却都返回 false */
	UFUNCTION(BlueprintCallable, Category = "怪物|技能")
	bool ActivateMeleeAbility();

	UFUNCTION(BlueprintCallable, Category = "怪物|表现")
	void PlayHitReact();

protected:
	virtual void BeginPlay() override;

	/** 每帧只做一件事：站着的时候转身盯着玩家（和 Boss 一样的做法） */
	virtual void Tick(float DeltaSeconds) override;

private:
	/** 灌初始属性（复用玩家那套通用 GE，数值走 SetByCaller） */
	void InitAttributes();

	/** 授近战技能，句柄留着给行为树按需激活 */
	void GrantMonsterAbilities();

	/** 起行为树（自动附身 AI 控制器，黑板由 BT 资产指定） */
	void StartMonsterBehaviorTree();

	/** 每 0.5 秒把玩家写进黑板 TargetActor，怪就会一直追人 */
	void RefreshBlackboardTarget();

	void HandleHealthChanged(const FOnAttributeChangeData& Data);

	void HandleDeath();

	/** 出招前对准玩家，并停住一小会儿（时长取蒙太奇长度） */
	void BeginAttackFacing();

	void EndAttackFacing();

	/** 转身对准玩家；bVerbose = true 时无条件转并打日志（出招那一帧用） */
	void FaceTarget(bool bVerbose = false);

	/** 站着（或出招中）就盯着玩家，跑动中交给移动组件的"朝移动方向转" */
	void UpdateFacing();

	bool IsStationary() const;

public:
	UPROPERTY()
	FGameplayAbilitySpecHandle MeleeAbilityHandle;

private:
	bool bIsDead = false;

	bool bAttackLocked = false;

	/** 上一轮"在不在追击圈里"，只在状态翻转时打日志，避免刷屏 */
	bool bWasInChaseRange = false;

	float LastHitReactTime = -100.f;

	FTimerHandle AttackFacingTimerHandle;

	FTimerHandle TargetRefreshTimerHandle;
};
