#include "MyMonsterCharacter.h"

#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GE_InitAttributes_FromGameInstance.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "Kismet/GameplayStatics.h"
#include "MyArenaSubsystem.h"
#include "MyBossMeleeAbility.h"
#include "MyGameplayAbility.h"
#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"
#include "TimerManager.h"

AMyMonsterCharacter::AMyMonsterCharacter()
{
	// 每帧要做的事只有"站着时转身盯人"，开销很小（和 Boss 一样）
	PrimaryActorTick.bCanEverTick = true;

	// 单机游戏，不需要复制：ASC 只要能正常算属性就行
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));

	AttributeSet = CreateDefaultSubobject<UPlayerAbilitySystemAttributeSet>(TEXT("AttributeSet"));

	// 出生 / 摆放时自动附身 AI 控制器，行为树才有地方跑
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// 朝移动方向转身（不是朝控制器），追人看起来自然
	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.f, 540.f, 0.f);
	}

	// 默认复用现成的近战技能类：它只是"靠近打一下"，和 Boss 没有绑定关系
	MeleeAbilityClass = UMyBossMeleeAbility::StaticClass();
}

void AMyMonsterCharacter::BeginPlay()
{
	Super::BeginPlay();

	// BP 资产里存的旧值会盖掉构造函数里的设置，所以运行时再强制一次（和 Boss 一样的处理）
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->bUseControllerDesiredRotation = false;
	}

	// 诊断日志：一眼看出 BP 里到底把转向/速度存成了多少
	UE_LOG(LogTemp, Log, TEXT("[怪物] %s 朝向/速度：Yaw跟随控制器=%s | 朝移动方向转=%s | 旋转速率=%.0f | 最大步行速度=%.0f"),
		*GetName(),
		bUseControllerRotationYaw ? TEXT("是") : TEXT("否"),
		(GetCharacterMovement() && GetCharacterMovement()->bOrientRotationToMovement) ? TEXT("是") : TEXT("否"),
		GetCharacterMovement() ? GetCharacterMovement()->RotationRate.Yaw : 0.f,
		GetCharacterMovement() ? GetCharacterMovement()->MaxWalkSpeed : 0.f);

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);

		// 血变了就通知：掉血播受击、血到 0 走死亡
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UPlayerAbilitySystemAttributeSet::GetHealthAttribute())
			.AddUObject(this, &AMyMonsterCharacter::HandleHealthChanged);
	}

	InitAttributes();
	GrantMonsterAbilities();
	StartMonsterBehaviorTree();

	// 每 0.5 秒把玩家写进黑板，怪就会一直有目标追
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(TargetRefreshTimerHandle, this, &AMyMonsterCharacter::RefreshBlackboardTarget, 0.5f, true);
	}
}

// ============================================================================
// 转身盯人
// ============================================================================

void AMyMonsterCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateFacing();
}

void AMyMonsterCharacter::UpdateFacing()
{
	if (bIsDead)
	{
		return;
	}

	// 出招中：照样跟着玩家转（这是和 Boss 的区别 —— Boss 出招方向锁死，怪要一直贴着你）
	// 跑动中：交给移动组件的"朝移动方向转"，这里插手反而会被冲掉
	if (!bAttackLocked && !IsStationary())
	{
		return;
	}

	FaceTarget(false);
}

// ============================================================================
// 属性
// ============================================================================

void AMyMonsterCharacter::InitAttributes()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// 和 Boss 用同一个通用 GE，数值走 SetByCaller，只是这次传怪自己的数
	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(UGE_InitAttributes_FromGameInstance::StaticClass(), 1.0f, Context);
	if (!Spec.IsValid())
	{
		return;
	}

	// 顺序要点：先上限、后当前值，否则当前值会被夹成 0
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_MaxHealth.GetTag(), MaxHealthValue);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Health.GetTag(), MaxHealthValue);

	// 怪不用蓝：显式写 0，免得 GE 刷"找不到 SetByCaller"的警告
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_MaxMana.GetTag(), 0.0f);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Mana.GetTag(), 0.0f);

	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Attack.GetTag(), AttackValue);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Defense.GetTag(), DefenseValue);

	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
}

void AMyMonsterCharacter::GrantMonsterAbilities()
{
	if (!AbilitySystemComponent || !MeleeAbilityClass)
	{
		return;
	}

	// 行为树直接按句柄激活，不需要输入标签
	FGameplayAbilitySpec Spec(MeleeAbilityClass, 1);
	MeleeAbilityHandle = AbilitySystemComponent->GiveAbility(Spec);
}

float AMyMonsterCharacter::GetHealth() const
{
	if (!AbilitySystemComponent || !AttributeSet)
	{
		return 0.f;
	}
	return AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetHealthAttribute());
}

float AMyMonsterCharacter::GetMaxHealth() const
{
	if (!AbilitySystemComponent || !AttributeSet)
	{
		return 0.f;
	}
	return AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute());
}

float AMyMonsterCharacter::GetHealthPercent() const
{
	const float MaxHealth = GetMaxHealth();
	return MaxHealth > 0.f ? FMath::Clamp(GetHealth() / MaxHealth, 0.f, 1.f) : 0.f;
}

// ============================================================================
// AI
// ============================================================================

void AMyMonsterCharacter::StartMonsterBehaviorTree()
{
	if (!BehaviorTreeAsset)
	{
		return;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		UE_LOG(LogTemp, Warning, TEXT("[怪物] %s 没有 AI 控制器，行为树没启动"), *GetName());
		return;
	}

	AIController->RunBehaviorTree(BehaviorTreeAsset);
}

void AMyMonsterCharacter::RefreshBlackboardTarget()
{
	if (bIsDead)
	{
		return;
	}

	AAIController* AIController = Cast<AAIController>(GetController());
	if (!AIController)
	{
		return;
	}

	if (UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent())
	{
		AActor* Target = GetTargetActor();
		Blackboard->SetValueAsObject(BlackboardTargetKeyName, Target);

		// 没有玩家：清掉范围标记，行为树停下（不追、不打）
		if (!Target)
		{
			Blackboard->SetValueAsFloat(BlackboardDistanceKeyName, 0.f);
			Blackboard->SetValueAsBool(BlackboardInRangeKeyName, false);
			bWasInChaseRange = false;
			return;
		}

		// 只算水平距离：坡上坡下时不会因为高度差被判成"太远"
		const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
		const float Distance2D = FVector(ToTarget.X, ToTarget.Y, 0.f).Size();

		Blackboard->SetValueAsFloat(BlackboardDistanceKeyName, Distance2D);

		// DetectRadius <= 0 视为不限距离（沿用"全图追"的老行为）
		const bool bInRange = (DetectRadius <= 0.f) || (Distance2D <= DetectRadius);
		Blackboard->SetValueAsBool(BlackboardInRangeKeyName, bInRange);

		// 只在"进圈 / 出圈"那一刻打一行：能证明行为树确实拿到了玩家、圈有多大
		if (bInRange != bWasInChaseRange)
		{
			bWasInChaseRange = bInRange;
			UE_LOG(LogTemp, Log, TEXT("[怪物] %s %s：距离=%.0f 警戒半径=%.0f"),
				*GetName(), bInRange ? TEXT("进入追击范围") : TEXT("离开追击范围"), Distance2D, DetectRadius);
		}
	}
}

AActor* AMyMonsterCharacter::GetTargetActor() const
{
	// 单机只有一个玩家：直接取 0 号，不用感知组件
	return UGameplayStatics::GetPlayerPawn(this, TargetPlayerIndex);
}

bool AMyMonsterCharacter::IsTargetInAttackRange() const
{
	const AActor* Target = GetTargetActor();
	if (!Target)
	{
		return false;
	}

	// 只算水平距离：怪站在坡上时不会因为高度差判成"够不着"
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	const float Distance2D = FVector(ToTarget.X, ToTarget.Y, 0.f).Size();

	return Distance2D <= AttackRange;
}

void AMyMonsterCharacter::FaceTarget(bool bVerbose)
{
	const AActor* Target = GetTargetActor();
	if (!Target)
	{
		return;
	}

	// 只算水平方向：玩家在坡上/坡下时不要仰头低头
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	const FVector ToTarget2D = FVector(ToTarget.X, ToTarget.Y, 0.f);
	if (ToTarget2D.SizeSquared() <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float PreYaw = GetActorRotation().Yaw;
	const float DesiredYaw = ToTarget2D.Rotation().Yaw;
	const float DeltaYaw = FMath::Abs(FMath::FindDeltaAngleDegrees(PreYaw, DesiredYaw));

	// 每帧调的时候角度差很小就别动：避免微抖，也不刷日志
	if (!bVerbose && DeltaYaw < 2.f)
	{
		return;
	}

	SetActorRotation(FRotator(0.f, DesiredYaw, 0.f));

	// 只在出招那一帧、或转身超过 15 度时打日志（一眼看出"它真的跟着玩家转了"）
	if (bVerbose || DeltaYaw > 15.f)
	{
		UE_LOG(LogTemp, Log, TEXT("[怪物] %s 转向玩家：原朝向=%.0f 目标朝向=%.0f 设置后=%.0f | 距离=%.0f"),
			*GetName(), PreYaw, DesiredYaw, GetActorRotation().Yaw, ToTarget2D.Size());
	}
}

bool AMyMonsterCharacter::IsStationary() const
{
	return GetVelocity().SizeSquared2D() <= 100.f;
}

// ============================================================================
// 出招
// ============================================================================

bool AMyMonsterCharacter::ActivateMeleeAbility()
{
	if (bIsDead || !AbilitySystemComponent || !MeleeAbilityHandle.IsValid())
	{
		return false;
	}

	// 正在出招（已经站定锁住）就直接拒绝。
	// 不加这一条的话：行为树每帧重试 -> 每帧重新站定 -> 恢复计时器被无限推后，
	// 怪就会永久卡在"站定"状态，动都动不了（表现得像走得很慢 / 卡住）。
	if (bAttackLocked)
	{
		return false;
	}

	// 还在跑就先不砍：行为树会继续追，站定了再来
	if (!IsStationary())
	{
		return false;
	}

	BeginAttackFacing();

	const bool bActivated = AbilitySystemComponent->TryActivateAbility(MeleeAbilityHandle);
	if (!bActivated)
	{
		// 没放出来（多半是冷却中），马上把移动恢复，别让怪白站着
		EndAttackFacing();
	}
	else if (AttackMontage)
	{
		// 表现层：技能已经放出来了才播攻击动作。
		// 放在这里而不是技能里，是为了"不改技能子类也能换动作"——变体只要换这一项。
		PlayAnimMontage(AttackMontage);
	}

	return bActivated;
}

void AMyMonsterCharacter::BeginAttackFacing()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
		Movement->bOrientRotationToMovement = false;
	}
	bAttackLocked = true;

	// 出招那一帧强制对准并打日志（之后每帧 Tick 会继续跟着玩家转）
	FaceTarget(true);

	// 站定时长取招式蒙太奇长度；没配蒙太奇就兜底 1.2 秒
	float HoldTime = 1.2f;
	if (MeleeAbilityClass)
	{
		if (const UMyGameplayAbility* AbilityDefaults = MeleeAbilityClass->GetDefaultObject<UMyGameplayAbility>())
		{
			if (AbilityDefaults->Montage)
			{
				HoldTime = FMath::Max(0.3f, AbilityDefaults->Montage->GetPlayLength());
			}
		}
	}

	// 表现用的攻击蒙太奇比技能蒙太奇长时，站定时间要跟长的那个走，
	// 否则招还没播完人就又走了（看起来像"砍一半转身跑"）
	if (AttackMontage)
	{
		HoldTime = FMath::Max(HoldTime, AttackMontage->GetPlayLength());
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(AttackFacingTimerHandle, this, &AMyMonsterCharacter::EndAttackFacing, HoldTime, false);
	}
}

void AMyMonsterCharacter::EndAttackFacing()
{
	bAttackLocked = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
		Movement->bOrientRotationToMovement = true;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AttackFacingTimerHandle);
	}
}

// ============================================================================
// 受击 / 死亡
// ============================================================================

void AMyMonsterCharacter::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	if (bIsDead)
	{
		return;
	}

	if (Data.NewValue <= 0.f)
	{
		HandleDeath();
		return;
	}

	if (Data.NewValue < Data.OldValue)
	{
		PlayHitReact();
	}
}

void AMyMonsterCharacter::PlayHitReact()
{
	if (!HitReactMontage || bIsDead)
	{
		return;
	}

	// 正在出招就不插受击动作：招式播一半被切掉看起来像挥空
	if (bAttackLocked)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}

	if (AnimInstance->IsAnyMontagePlaying())
	{
		return;
	}

	// 被连打时限频，免得每一下都从头播
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastHitReactTime < HitReactCooldown)
	{
		return;
	}
	LastHitReactTime = Now;

	AnimInstance->Montage_Play(HitReactMontage, 1.0f);
}

void AMyMonsterCharacter::HandleDeath()
{
	if (bIsDead)
	{
		return;
	}
	bIsDead = true;

	// 先告诉行为树"结束了"：写黑板布尔 + 直接停逻辑，双保险
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent())
		{
			Blackboard->SetValueAsBool(BlackboardDeadKeyName, true);
		}

		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("MonsterDead"));
		}
	}

	// 停掉"刷新目标"的定时器，尸体不需要继续找人
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TargetRefreshTimerHandle);
		World->GetTimerManager().ClearTimer(AttackFacingTimerHandle);
	}

	// 记一次击杀：没在考核里时 ReportKill 只返回 0，不会污染成绩
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UMyArenaSubsystem* Arena = GameInstance->GetSubsystem<UMyArenaSubsystem>())
		{
			Arena->ReportKill(1);
		}
	}

	// 死亡表现（倒地动画 / 特效）交给蓝图
	OnMonsterDied();
}
