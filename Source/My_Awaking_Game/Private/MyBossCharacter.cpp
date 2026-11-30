#include "MyBossCharacter.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GE_BossEnrage.h"
#include "GE_DeathAura.h"
#include "GE_InitAttributes_FromGameInstance.h"
#include "GE_InstantDeath.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MyBossMeleeAbility.h"
#include "MyBossSkillAbility.h"
#include "MyBossStrikeAbility.h"
#include "MyBossSwampAbility.h"
#include "MyGameplayAbility.h"
#include "MyGameplayTags.h"
#include "Perception/PawnSensingComponent.h"
#include "PlayerAbilitySystemAttributeSet.h"
#include "TimerManager.h"

namespace
{
	// 当前关卡里活着的 Boss。血条 UI 直接读它，省掉蓝图里「Get All Actors Of Class」那套搜类逻辑。
	// 用弱引用：关卡切换或 Boss 销毁后自动变空，不会吊着一个已经没了的对象。
	TWeakObjectPtr<AMyBossCharacter> GActiveBoss;
}

AMyBossCharacter::AMyBossCharacter()
{
	// Boss 主要靠行为树驱动，但禁锢（定身）需要一个每帧检查的入口
	PrimaryActorTick.bCanEverTick = true;

	// 原生 ASC：Boss 的招式由行为树按句柄激活，没有"输入标签"这一层，
	// 所以不需要玩家那个带输入标签功能的子类。
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// 属性容器和玩家共用同一个类，挂在 Boss（ASC 拥有者）身上，ASC 会自动发现它
	AttributeSet = CreateDefaultSubobject<UPlayerAbilitySystemAttributeSet>(TEXT("AttributeSet"));

	// 技能类默认指向 C++ 类；蓝图 Class Defaults 里想换也行，但一般不用换
	MeleeAbilityClass = UMyBossMeleeAbility::StaticClass();

	// 招式表默认三档，和三个阶段一一对应：
	//   一阶段 = 加速死亡气息，二阶段追加死亡沼泽，三阶段再追加死亡凝视。
	// 在 BP_Boss 的 Class Defaults 里可以整表替换，也可以在后面继续追加新招式。
	{
		FBossAbilitySlot AuraSlot;
		AuraSlot.AbilityClass = UMyBossSkillAbility::StaticClass();
		AuraSlot.UnlockPhase = 1;
		PhaseAbilitySlots.Add(AuraSlot);

		FBossAbilitySlot SwampSlot;
		SwampSlot.AbilityClass = UMyBossSwampAbility::StaticClass();
		SwampSlot.UnlockPhase = 2;
		PhaseAbilitySlots.Add(SwampSlot);

		FBossAbilitySlot StrikeSlot;
		StrikeSlot.AbilityClass = UMyBossStrikeAbility::StaticClass();
		StrikeSlot.UnlockPhase = 3;
		PhaseAbilitySlots.Add(StrikeSlot);
	}

	// 三个效果也都是 C++ 类
	EnrageEffectClass = UGE_BossEnrage::StaticClass();
	DeathAuraEffectClass = UGE_DeathAura::StaticClass();
	InstantDeathEffectClass = UGE_InstantDeath::StaticClass();

	// Boss 的"AI 开关"也在 C++ 里配好：
	//   1) 指定用引擎自带的 AIController（不用再建一个 AIController 蓝图资产）
	//   2) 出生/摆放时自动附身，这样 BeginPlay 里就能拿到控制器去跑行为树
	// 想换成自己的控制器子类，在 BP_Boss 的 Class Defaults 里改 AI Controller Class 即可。
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// ===== 转身 / 移动朝向 =====
	// 走"和普通角色一样"的经典配置：
	//   bOrientRotationToMovement = true  → 身体朝着"跑的方向"转，所以冲向玩家时就是正面朝他跑
	//   bUseControllerRotationYaw = false → 别被控制器的视线拽着走（那会变成侧着滑）
	// 出招那一瞬间才临时关掉 OrientRotationToMovement + 手动对准玩家，见 BeginAttackFacing()。
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->bUseControllerDesiredRotation = false;
		Movement->RotationRate = FRotator(0.f, 720.f, 0.f);
	}

	// ===== 感知（PawnSensing）：替代"每帧全局找玩家"的老做法 =====
	// 只负责"看到玩家"；灵敏度参数都能在 BP_Boss 的细节面板里调。
	PawnSensing = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSensing"));
	PawnSensing->SensingInterval = 0.5f;
	PawnSensing->SightRadius = 3000.f;
	PawnSensing->SetPeripheralVisionAngle(90.f);
	PawnSensing->bOnlySensePlayers = true;
}

UAbilitySystemComponent* AMyBossCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMyBossCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 把自己登记成"当前 Boss"：血条 UMG 通过 GetActiveBoss() 直接取，
	// 这样即使 UI 比 Boss 早创建（跨关卡 / 延迟生成），也能在下一帧就绑上。
	GActiveBoss = this;
	// 诊断：关卡里如果不止一个 Boss，血条会绑到最后登记的那个，打另一个时数字就不动
	UE_LOG(LogTemp, Warning, TEXT("[Boss] 登记为当前 Boss：%s"), *GetName());

	// 再强制一次朝向设置：BP_Boss 资产里已经存了这两个属性的旧值（建蓝图时的默认值），
	// 类默认值会盖掉构造函数里的设置，所以只在构造函数改是不够的，必须在运行时落地。
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		// 像普通角色一样：身体朝着跑的方向转（冲向玩家时就是正面跑）。
		// 出招那一瞬间会临时关掉，见 BeginAttackFacing()。
		Movement->bOrientRotationToMovement = true;
		Movement->bUseControllerDesiredRotation = false;
		Movement->RotationRate = FRotator(0.f, 720.f, 0.f);
	}

	// 绑定感知：看到玩家就记下来，行为树 Service 会优先追这个目标
	if (PawnSensing)
	{
		PawnSensing->OnSeePawn.AddDynamic(this, &AMyBossCharacter::HandleSeePawn);
	}

	// 诊断日志：确认运行时这几个开关到底是不是想要的值
	// （如果还是旧值，说明 BP 资产里存的又把这里盖掉了，那就得去蓝图面板手动改）
	UE_LOG(LogTemp, Warning, TEXT("[Boss] 朝向设置: Yaw跟随控制器=%s | 朝移动方向转=%s | 朝控制器看向转=%s"),
		bUseControllerRotationYaw ? TEXT("是（错）") : TEXT("否（对）"),
		(GetCharacterMovement() && GetCharacterMovement()->bOrientRotationToMovement) ? TEXT("是（对）") : TEXT("否（错）"),
		(GetCharacterMovement() && GetCharacterMovement()->bUseControllerDesiredRotation) ? TEXT("是") : TEXT("否"));

	// 单机单角色：Owner 和 Avatar 都是 Boss 自己
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}

	// 先授技能，再灌属性：灌属性时会广播血量变化，UMG / 行为树那时已经能读到正常数值
	GrantBossAbilities();
	InitAttributes();

	// 血量变化的监听必须放在"灌属性之后"：否则人手还没到位、上限还是 0，容易被误判成"残血狂暴"或"已死亡"
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UPlayerAbilitySystemAttributeSet::GetHealthAttribute())
			.AddUObject(this, &AMyBossCharacter::HandleHealthChanged);
	}

	// 开局就给玩家挂死亡气息，并起 180 秒倒计时
	TryAttachDeathAura();

	// 最后才启动行为树：上面该授的技能、该灌的属性都到位了，行为树第一帧就能读到正常数值
	StartBossBehaviorTree();
}

void AMyBossCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 关卡切换 / Boss 被销毁：把登记清掉，血条控件下一帧就会自动隐藏
	if (GActiveBoss.Get() == this)
	{
		GActiveBoss.Reset();
	}

	Super::EndPlay(EndPlayReason);
}

AMyBossCharacter* AMyBossCharacter::GetActiveBoss()
{
	return GActiveBoss.Get();
}

void AMyBossCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateRootState();

	// 站住不动时就转向玩家：玩家绕到身后，Boss 自己会转过去。
	// 跑动中的朝向由移动组件的"朝移动方向转"负责，所以这个函数自己会判断该不该管。
	UpdateFacing();
}

void AMyBossCharacter::UpdateFacing()
{
	// 三种情况不转，各有各的负责人：
	//   1) 死了 —— 死人不用转身
	//   2) 正在出招 —— BeginAttackFacing 已经对准并锁住了，这里再转会打乱动作
	//   3) 还在移动 —— 移动组件的"朝移动方向转"在管，转过去反而会被冲掉
	if (bIsDead || bAttackLocked || !IsStationary())
	{
		return;
	}

	// 站着就每帧对准玩家（FaceTarget 内部对小角度做了跳过，不会每帧抖动 / 刷日志）
	FaceTarget(false);
}

bool AMyBossCharacter::IsRooted() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(MyTags::State_Debuff_Rooted.GetTag());
}

void AMyBossCharacter::UpdateRootState()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	const bool bShouldRoot = IsRooted();
	if (bShouldRoot == bIsRooted)
	{
		return; // 状态没变，别每帧来回切移动模式
	}
	bIsRooted = bShouldRoot;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement)
	{
		return;
	}

	if (bIsRooted)
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
		UE_LOG(LogTemp, Log, TEXT("[状态] Boss 被禁锢：禁止移动"));
	}
	else if (!bAttackLocked)
	{
		// 不在出招里才恢复移动；出招中由 EndAttackFacing 负责恢复
		Movement->SetMovementMode(MOVE_Walking);
		UE_LOG(LogTemp, Log, TEXT("[状态] Boss 解除禁锢：恢复移动"));
	}
}

// ============================================================================
// 属性初始化
// ============================================================================

void AMyBossCharacter::InitAttributes()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// 复用玩家那套「从 GameInstance 灌属性」的 GE —— 它本身就是通用的，只是数值走 SetByCaller 传。
	// 这里 Boss 传自己的 100 / 12 / 1，就不用再多造一个只改数字的 GE 类。
	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(UGE_InitAttributes_FromGameInstance::StaticClass(), 1.0f, Context);
	if (!Spec.IsValid())
	{
		return;
	}

	// 顺序要点：**先上限、后当前值**，否则当前值会被 AttributeSet 的夹持逻辑夹成 0
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_MaxHealth.GetTag(), MaxHealthValue);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Health.GetTag(), MaxHealthValue);

	// Boss 不用蓝：显式写 0，免得 GE 找不到 SetByCaller 数值刷一堆警告
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_MaxMana.GetTag(), 0.0f);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Mana.GetTag(), 0.0f);

	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Attack.GetTag(), AttackValue);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Defense.GetTag(), DefenseValue);

	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
}

void AMyBossCharacter::GrantBossAbilities()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// Boss 的技能不给输入标签，行为树直接按句柄激活，所以这里把句柄存下来
	if (MeleeAbilityClass)
	{
		FGameplayAbilitySpec Spec(MeleeAbilityClass, 1);
		MeleeAbilityHandle = AbilitySystemComponent->GiveAbility(Spec);
	}

	// 招式表：按数组顺序授予，句柄存到同下标的数组里，激活时靠下标一一对应
	PhaseAbilityHandles.Reset();
	PhaseAbilityHandles.SetNum(PhaseAbilitySlots.Num());

	for (int32 Index = 0; Index < PhaseAbilitySlots.Num(); ++Index)
	{
		const FBossAbilitySlot& Slot = PhaseAbilitySlots[Index];
		if (!Slot.AbilityClass)
		{
			// 诊断：招式表里这一项是空的，说明 BP_Boss 的 PhaseAbilitySlots 没填全
			UE_LOG(LogTemp, Warning, TEXT("[Boss] 招式表第 %d 项为空（没填技能类），跳过"), Index);
			continue;
		}

		FGameplayAbilitySpec Spec(Slot.AbilityClass, 1);
		PhaseAbilityHandles[Index] = AbilitySystemComponent->GiveAbility(Spec);

		// 诊断：一行一个招式，把"到底授了哪几个、句柄有没有拿到"讲清楚
		UE_LOG(LogTemp, Warning, TEXT("[Boss] 授予招式[%d]：%s（阶段 %d，句柄有效=%s）"),
			Index, *Slot.AbilityClass->GetName(), Slot.UnlockPhase,
			PhaseAbilityHandles[Index].IsValid() ? TEXT("是") : TEXT("否"));
	}

	UE_LOG(LogTemp, Warning, TEXT("[Boss] 招式授予完成：一共 %d 项，句柄数组 %d 个"), PhaseAbilitySlots.Num(), PhaseAbilityHandles.Num());
}

// ============================================================================
// AI / 行为树
// ============================================================================

void AMyBossCharacter::StartBossBehaviorTree()
{
	// 没配行为树资产就什么都不做：属性、狂暴、死亡气息这些 C++ 逻辑照跑，只是 Boss 不放招
	if (!BehaviorTreeAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Boss] 没配 Behavior Tree Asset（BP_Boss 类默认值里是空的），行为树不会启动，Boss 会站着不动"));
		return;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		// 控制器没到位（比如 Auto Possess AI 在 BP_Boss 里被关了）就先不跑，日志里也能看出来
		UE_LOG(LogTemp, Warning, TEXT("[Boss] 没拿到 AIController，行为树没启动。检查 BP_Boss 的 AI Controller Class / Auto Possess AI"));
		return;
	}

	// 跑树：黑板（BB_Boss）由 BT_Boss 资产里的 Blackboard Asset 字段指定，这里不用再传
	const bool bStarted = AIController->RunBehaviorTree(BehaviorTreeAsset);
	UE_LOG(LogTemp, Log, TEXT("[Boss] 行为树启动 %s：%s"), bStarted ? TEXT("成功") : TEXT("失败"), *BehaviorTreeAsset->GetName());
}

// ============================================================================
// 给行为树用的技能激活接口
// ============================================================================

bool AMyBossCharacter::ActivateMeleeAbility()
{
	if (bIsDead || !AbilitySystemComponent || !MeleeAbilityHandle.IsValid())
	{
		return false;
	}

	// 只在站定时出手：还在跑就先不砍（行为树会继续追，追上停稳了再砍）
	if (!IsStationary())
	{
		return false;
	}

	// 先对准玩家再出手（出招期间锁住移动和朝向，招式不会被跑动冲掉）
	BeginAttackFacing(MeleeAbilityClass);

	// 冷却 / "正在放别的技能"这些互斥，全部由技能基类的标签机制挡住，这里不用再判断
	const bool bActivated = AbilitySystemComponent->TryActivateAbility(MeleeAbilityHandle);

	// 没放出来（冷却中）就把移动和朝向恢复，别让 Boss 白站着对人
	if (!bActivated)
	{
		EndAttackFacing();
	}

	return bActivated;
}

int32 AMyBossCharacter::GetCurrentPhase() const
{
	const float Health = GetHealth();

	// 血线从低到高判：先看是不是已经掉到三阶段，再看二阶段，都不满足就是一阶段
	if (Health <= Phase3HealthThreshold)
	{
		return 3;
	}

	if (Health <= Phase2HealthThreshold)
	{
		return 2;
	}

	return 1;
}

bool AMyBossCharacter::ActivateBestAvailableSkill()
{
	if (bIsDead || !AbilitySystemComponent)
	{
		if (ShouldLogCastFailure())
		{
			UE_LOG(LogTemp, Warning, TEXT("[Boss] 放技能失败：%s"), !AbilitySystemComponent ? TEXT("没有 ASC") : TEXT("已死亡"));
		}
		return false;
	}

	// 还在跑就先不放大招：追上停稳了再放（和近战同一条规则）
	if (!IsStationary())
	{
		if (ShouldLogCastFailure())
		{
			UE_LOG(LogTemp, Warning, TEXT("[Boss] 放技能失败：还在移动（速度 %.0f cm/s）"), GetVelocity().Size2D());
		}
		return false;
	}

	const int32 Phase = GetCurrentPhase();

	// ===== 诊断用：把"每一项为什么没被放出来"攒成一句话，最后一次性打出来 =====
	// 排查 Boss 不放招时，看这一行就够了，不用一层层往上猜。
	FString SkipReason;
	int32 UnlockedCount = 0;	// 本阶段理论可用（已解锁 + 有句柄）的招式数
	int32 TriedCount = 0;		// 真正调了 TryActivateAbility 的次数

	// 从"解锁阶段最高"的那一项开始试：三阶段技能优先，其次二阶段，最后才是一阶段
	for (int32 Index = PhaseAbilitySlots.Num() - 1; Index >= 0; --Index)
	{
		const FBossAbilitySlot& Slot = PhaseAbilitySlots[Index];

		if (!Slot.AbilityClass)
		{
			SkipReason += FString::Printf(TEXT("[%d]类为空 "), Index);
			continue;
		}

		if (Slot.UnlockPhase > Phase)
		{
			// 正常：这一档还没到解锁阶段
			SkipReason += FString::Printf(TEXT("[%d]%s 未解锁(需阶段%d) "), Index, *Slot.AbilityClass->GetName(), Slot.UnlockPhase);
			continue;
		}

		if (!PhaseAbilityHandles.IsValidIndex(Index) || !PhaseAbilityHandles[Index].IsValid())
		{
			// 异常：已解锁但没句柄 —— 说明 GrantBossAbilities 时没授予成功
			SkipReason += FString::Printf(TEXT("[%d]%s 没有句柄(没授予成功) "), Index, *Slot.AbilityClass->GetName());
			continue;
		}

		++UnlockedCount;
		++TriedCount;

		// 冷却中 / 正在放别的技能 都会让 TryActivate 返回 false，于是自动去试下一个
		if (AbilitySystemComponent->TryActivateAbility(PhaseAbilityHandles[Index]))
		{
			BeginAttackFacing(Slot.AbilityClass);
			UE_LOG(LogTemp, Log, TEXT("[Boss] 放出阶段 %d 招式：%s"), Slot.UnlockPhase, *Slot.AbilityClass->GetName());
			return true;
		}

		// 异常：技能存在、已解锁、有句柄，但激活被拒 —— 常见原因是冷却中，或上一次技能还没结束
		SkipReason += FString::Printf(TEXT("[%d]%s 激活被拒(冷却中/上一次技能还没结束) "), Index, *Slot.AbilityClass->GetName());
	}

	// 全部没放出来：把原因一次打清楚（限频 2 秒一行，不然 Service 每 0.25 秒一喊就刷屏）
	if (ShouldLogCastFailure())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Boss] 放技能全部失败 | 阶段=%d 招式数=%d 句柄数=%d 本阶段可用=%d 尝试=%d | 技能槽被占=%s | 明细：%s"),
			Phase, PhaseAbilitySlots.Num(), PhaseAbilityHandles.Num(), UnlockedCount, TriedCount,
			AbilitySystemComponent->HasMatchingGameplayTag(MyTags::State_Ability_Activating.GetTag()) ? TEXT("是(上一个技能没结束)") : TEXT("否"),
			*SkipReason);
	}

	return false;
}

bool AMyBossCharacter::ShouldLogCastFailure()
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return true;
	}

	const float Now = World->GetTimeSeconds();
	if (Now - LastCastFailLogTime < 2.f)
	{
		return false;
	}

	LastCastFailLogTime = Now;
	return true;
}

bool AMyBossCharacter::IsStationary() const
{
	// 10 cm/s 以内算"站住了"（MoveTo 结束时速度会自然衰减到 0 附近）
	return GetVelocity().SizeSquared2D() <= 100.f;
}

void AMyBossCharacter::BeginAttackFacing(TSubclassOf<UMyGameplayAbility> AbilityClass)
{
	// 出招期间彻底停住：停速度 + 把移动模式切成 None，
	// 这样行为树就算在同帧又发 MoveTo，人也不会一边跑一边挥刀。
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
		Movement->bOrientRotationToMovement = false;
	}
	bAttackLocked = true;

	// 出招前对准玩家，并且强制打日志（方便复盘"这一下是不是正对着人砍的"）
	FaceTarget(true);

	// 锁定时间直接取招式蒙太奇的长度：动画播多久，人就站多久。
	// 没配蒙太奇就兜底 1.2 秒。
	float HoldTime = 1.2f;
	if (AbilityClass)
	{
		if (const UMyGameplayAbility* AbilityDefaults = AbilityClass->GetDefaultObject<UMyGameplayAbility>())
		{
			if (AbilityDefaults->Montage)
			{
				HoldTime = FMath::Max(0.3f, AbilityDefaults->Montage->GetPlayLength());
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[Boss] 站定出招：锁定移动 %.2f 秒"), HoldTime);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(AttackFacingTimerHandle, this, &AMyBossCharacter::EndAttackFacing, HoldTime, false);
	}
}

void AMyBossCharacter::EndAttackFacing()
{
	bAttackLocked = false;

	// 恢复移动：继续追玩家
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		// 被禁锢时先别恢复移动，等禁锢结束由 Tick 里的 UpdateRootState 恢复
		if (!IsRooted())
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
		else
		{
			Movement->DisableMovement();
		}
		Movement->bOrientRotationToMovement = true;
	}

	// 清掉还没到点的恢复定时器（技能没放出来时会提前调到这里）
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AttackFacingTimerHandle);
	}
}

AActor* AMyBossCharacter::GetSensedTarget() const
{
	return SensedTarget.Get();
}

void AMyBossCharacter::HandleSeePawn(APawn* SeenPawn)
{
	if (!SeenPawn || SeenPawn == this)
	{
		return;
	}

	SensedTarget = SeenPawn;
	UE_LOG(LogTemp, Log, TEXT("[Boss] 感知到玩家：%s"), *SeenPawn->GetName());
}

void AMyBossCharacter::FaceTarget(bool bVerbose)
{
	// 优先用感知到的目标；还没感知到时退回到"直接找 0 号玩家"
	APawn* Target = Cast<APawn>(SensedTarget.Get());
	if (!Target)
	{
		Target = UGameplayStatics::GetPlayerPawn(this, TargetPlayerIndex);
	}
	if (!Target)
	{
		return;
	}

	// 只取水平方向：玩家站在高处/低处时，Boss 不该仰着头或低着头
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	const FVector ToTarget2D = FVector(ToTarget.X, ToTarget.Y, 0.f);
	if (ToTarget2D.IsNearlyZero())
	{
		return;
	}

	const float PreYaw = GetActorRotation().Yaw;
	const float DesiredYaw = ToTarget2D.Rotation().Yaw;
	const float DeltaYaw = FMath::Abs(FMath::FindDeltaAngleDegrees(PreYaw, DesiredYaw));

	// 平时（Tick 每帧调）角度差很小就别动了：既省掉每帧 SetActorRotation 的微抖，也不会刷日志。
	// 出招对准（bVerbose = true）时无条件执行，保证"出手即正对玩家"。
	if (!bVerbose && DeltaYaw < 2.f)
	{
		return;
	}

	// 只做一个"瞬间对准"：平时跑动是"身体朝跑的方向"，
	// 但出招那一帧要求立刻正对玩家，所以这里直接设一次朝向（出招期间 OrientRotationToMovement 是关的，不会被冲掉）。
	// 注意不要再 StopMovementImmediately() —— 那会让行为树的 MoveTo 误判"到了/失败"，追击会卡住。
	SetActorRotation(FRotator(0.f, DesiredYaw, 0.f));

	// 日志只在两种情况打：出招对准，或者转身幅度超过 15 度（一眼能看出"Boss 跟着玩家转了"）。
	// 站着盯人时角度差往往是零点几度，不会刷屏。
	if (bVerbose || DeltaYaw > 15.f)
	{
		UE_LOG(LogTemp, Log, TEXT("[Boss] 转向玩家: 原朝向=%.0f 目标朝向=%.0f 设置后=%.0f"),
			PreYaw, DesiredYaw, GetActorRotation().Yaw);

		// 屏幕左上角也打一行，不用去翻输出日志就能看到
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(54321, 3.f, FColor::Green,
				FString::Printf(TEXT("Boss 转向: %.0f -> %.0f (实际 %.0f)"), PreYaw, DesiredYaw, GetActorRotation().Yaw));
		}
	}
}

// ============================================================================
// 狂暴
// ============================================================================

void AMyBossCharacter::ApplyEnrage()
{
	if (bEnraged || bIsDead || !AbilitySystemComponent || !EnrageEffectClass)
	{
		return;
	}

	// 血线把关必须写在这里，而不是只写在 HandleHealthChanged 里：
	// 行为树的 BTService_BossPhase 每 0.25 秒会无脑喊一次 ApplyEnrage()，
	// 如果这里不自己看血量，开局满血就会被喊成狂暴。
	// 属性还没灌（上限为 0）时也直接返回，免得开局就误判。
	const float MaxHealth = GetMaxHealth();
	if (MaxHealth <= 0.f || GetHealth() > MaxHealth * EnrageHealthPercent)
	{
		return;
	}

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(EnrageEffectClass, 1.0f, Context);
	if (!Spec.IsValid())
	{
		return;
	}

	// State.Boss.Enraged 由"施加方"塞进去（和冷却标签同一套路），不用在 GE 里配组件。
	// 技能基类看到这个标签就跳过冷却 -> 狂暴期间技能随便放。
	Spec.Data->DynamicGrantedTags.AddTag(MyTags::State_Boss_Enraged.GetTag());

	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());

	bEnraged = true;

	// 表现钩子：蓝图里播吼叫动画 / 变色特效，没实现就什么都不发生
	OnBossEnraged();
}

// ============================================================================
// 血量变化：狂暴检测 + 死亡检测
// ============================================================================

void AMyBossCharacter::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	if (bIsDead)
	{
		return;
	}

	// 诊断：确认「被打的那个 Boss」血量真的在掉，且掉的是不是血条绑定的同一个实例。
	// 如果这里一直不打印，说明伤害根本没作用到 Boss 身上；
	// 如果这里的名字和血条绑定的不是同一个，说明场上有多个 Boss。
	UE_LOG(LogTemp, Warning, TEXT("[Boss] %s 血量 %.0f -> %.0f（上限 %.0f）"),
		*GetName(), Data.OldValue, Data.NewValue, GetMaxHealth());

	// 死了优先处理，不要在同一个回调里又狂暴又死
	if (Data.NewValue <= 0.f)
	{
		HandleDeath();
		return;
	}

	// 掉血 = 受击：播一次受击动作（正在出招时会自己跳过）
	if (Data.NewValue < Data.OldValue)
	{
		PlayHitReact();
	}

	// 半血狂暴。
	// 这里做了自动触发，好处是「行为树还没搭好也能测到狂暴」；
	// 行为树的 Service 里再调一次 ApplyEnrage() 也不会重复生效（里面会挡）。
	if (!bEnraged)
	{
		const float MaxHealth = GetMaxHealth();
		if (MaxHealth > 0.f && Data.NewValue <= MaxHealth * EnrageHealthPercent)
		{
			ApplyEnrage();
		}
	}
}

void AMyBossCharacter::PlayHitReact()
{
	if (!HitReactMontage || bIsDead)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}

	// 正在出招（蒙太奇在播）就不插受击动作：
	// 招式动画播到一半被切掉，看起来像"挥空"，而且和刚才修的站定出招会打架。
	// 跑动 / 站立时状态机不占蒙太奇，所以照样能吃到受击动作。
	if (AnimInstance->IsAnyMontagePlaying())
	{
		return;
	}

	// 被连打时限频，免得每一下都从头重播
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastHitReactTime < HitReactCooldown)
	{
		return;
	}
	LastHitReactTime = Now;

	// 直接播蒙太奇：播完自动回 AnimBP 的 Locomotion 状态机。
	// 蒙太奇里的 Slot 名必须是 DefaultSlot，否则静默不播。
	AnimInstance->Montage_Play(HitReactMontage, 1.0f);
	UE_LOG(LogTemp, Log, TEXT("[受击] Boss 播放受击动作：%s"), *HitReactMontage->GetName());
}

void AMyBossCharacter::HandleDeath()
{
	if (bIsDead)
	{
		return;
	}
	bIsDead = true;

	// 告诉行为树"结束了"：先写黑板布尔（Decorator 靠它亮红灯），再直接停掉逻辑，双保险。
	// 以后想换键名 / 换中止方式，只改这一段就行。
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent())
		{
			Blackboard->SetValueAsBool(BlackboardDeadKeyName, true);
		}

		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("BossDead"));
		}
	}

	// Boss 死了就不该再拖着玩家一起死：撤掉气息 + 停掉 180 秒倒计时
	ClearDeathAura();

	// 死亡表现钩子（死亡动画 / 倒地特效）
	OnBossDied();
}

// ============================================================================
// 死亡气息：挂在玩家身上，开局立刻挂，一直挂着
// ============================================================================

void AMyBossCharacter::TryAttachDeathAura()
{
	if (bIsDead)
	{
		return;
	}

	// 玩家可能比 Boss 晚出生，找不到就过 0.25 秒再找一次
	AActor* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, TargetPlayerIndex);
	if (!PlayerPawn)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(PlayerSearchTimerHandle, this, &AMyBossCharacter::TryAttachDeathAura, 0.25f, false);
		}
		return;
	}

	ApplyDeathAuraToTarget(PlayerPawn);
}

void AMyBossCharacter::ApplyDeathAuraToTarget(AActor* TargetActor)
{
	if (!AbilitySystemComponent || !TargetActor || !DeathAuraEffectClass)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (!TargetASC)
	{
		return;
	}

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(DeathAuraEffectClass, 1.0f, Context);
	if (!Spec.IsValid())
	{
		return;
	}

	// 挂个标记标签：以后 UI（"你身上有死亡气息"的倒计时图标）或驱散逻辑靠它识别
	Spec.Data->DynamicGrantedTags.AddTag(MyTags::State_Debuff_DeathAura.GetTag());

	// 掉的是玩家的血，所以是 Boss 的 ASC 出效果、玩家的 ASC 当目标
	AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);

	DeathAuraTarget = TargetActor;

	// 180 秒到点直接死：用 C++ 定时器，而不是把 GE 的"周期"设成 180 秒
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(DeathAuraTimeoutTimerHandle, this, &AMyBossCharacter::OnDeathAuraTimeout, DeathAuraTimeout, false);
	}
}

void AMyBossCharacter::OnDeathAuraTimeout()
{
	// 到点：默认不处决玩家（本作玩家不死），只通知蓝图去弹「体验结束」提示。
	// 提示里玩家可以选「继续打 Boss」或者「回 AwakingMap 重新觉醒」。
	if (!bExecutePlayerOnAuraTimeout)
	{
		UE_LOG(LogTemp, Warning, TEXT("[气息] 到点（%.0f 秒）：体验结束，等待玩家选择"), DeathAuraTimeout);
		OnDeathAuraExpired();
		return;
	}

	AActor* Target = DeathAuraTarget.Get();
	if (!Target || !AbilitySystemComponent || !InstantDeathEffectClass)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!TargetASC)
	{
		return;
	}

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(InstantDeathEffectClass, 1.0f, Context);
	if (!Spec.IsValid())
	{
		return;
	}

	// 致死 GE 是把当前生命 Override 成 0，所以不管目标还剩多少血，结果都一样
	AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
}

float AMyBossCharacter::GetDeathAuraRemainingSeconds() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.f;
	}

	const FTimerManager& TimerManager = World->GetTimerManager();
	if (!TimerManager.IsTimerActive(DeathAuraTimeoutTimerHandle))
	{
		return 0.f;
	}

	return FMath::Max(0.f, TimerManager.GetTimerRemaining(DeathAuraTimeoutTimerHandle));
}

bool AMyBossCharacter::IsDeathAuraActive() const
{
	return GetDeathAuraRemainingSeconds() > 0.f;
}

void AMyBossCharacter::ClearDeathAura()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DeathAuraTimeoutTimerHandle);
		World->GetTimerManager().ClearTimer(PlayerSearchTimerHandle);
	}
	DeathAuraTimeoutTimerHandle.Invalidate();
	PlayerSearchTimerHandle.Invalidate();

	// 把"本 Boss 施加的气息"从目标身上撤掉（按来源效果撤，不会误伤其它来源的同类效果）
	if (AActor* Target = DeathAuraTarget.Get())
	{
		if (UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target))
		{
			if (DeathAuraEffectClass)
			{
				TargetASC->RemoveActiveGameplayEffectBySourceEffect(DeathAuraEffectClass, AbilitySystemComponent);
			}
		}
	}

	DeathAuraTarget = nullptr;
}

// ============================================================================
// 属性读取
// ============================================================================

float AMyBossCharacter::GetHealth() const
{
	return AttributeSet ? AttributeSet->GetHealth() : 0.0f;
}

float AMyBossCharacter::GetMaxHealth() const
{
	return AttributeSet ? AttributeSet->GetMaxHealth() : 0.0f;
}

float AMyBossCharacter::GetHealthPercent() const
{
	const float MaxHealth = GetMaxHealth();
	return MaxHealth > 0.f ? GetHealth() / MaxHealth : 0.0f;
}

float AMyBossCharacter::GetAttack() const
{
	return AttributeSet ? AttributeSet->GetAttack() : 0.0f;
}

float AMyBossCharacter::GetDefense() const
{
	return AttributeSet ? AttributeSet->GetDefense() : 0.0f;
}
