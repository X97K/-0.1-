#include "BTService_BossPhase.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "MyBossCharacter.h"
#include "UObject/UnrealType.h"

UBTService_BossPhase::UBTService_BossPhase()
{
	// 血量检测不用太勤，四分之一秒一次足够，也省性能
	Interval = 0.25f;
	RandomDeviation = 0.05f;

	// 行为树编辑器里显示的名字（不写也行，写了更好找）
	NodeName = TEXT("Boss 阶段检测");
}

void UBTService_BossPhase::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	// 服务挂在 Boss 的行为树上，所以 OwnerComp 的 AI 拥有者就是 Boss
	AAIController* AIController = OwnerComp.GetAIOwner();
	AMyBossCharacter* Boss = AIController ? Cast<AMyBossCharacter>(AIController->GetPawn()) : nullptr;
	if (!Boss)
	{
		return;
	}

	// 到半血就把狂暴挂上（"什么时候狂暴"的血线把关写在 AMyBossCharacter::ApplyEnrage 里，这里放心喊）
	Boss->ApplyEnrage();

	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Blackboard)
	{
		return;
	}

	// 阶段号：行为树后面的分支靠它分流（1 / 2 / 3）
	Blackboard->SetValueAsInt(PhaseKeyName, Boss->GetCurrentPhase());

	// 寻敌 + 测距：单机就锁 0 号玩家。
	// 把"打谁"和"离多远"都刷进黑板，行为树里就能直接用内置的「Blackboard 条件」装饰器
	// 判断距离（比如 DistanceToTarget <= 250），既不用自己写装饰器，也不用给关卡装 NavMesh。
	// 目标优先取 PawnSensing 感知到的玩家；还没感知到就直接找 0 号玩家兜底
	APawn* Target = Cast<APawn>(Boss->GetSensedTarget());
	if (!Target)
	{
		Target = UGameplayStatics::GetPlayerPawn(Boss, 0);
	}

	if (Target)
	{
		const float Distance = Boss->GetDistanceTo(Target);
		Blackboard->SetValueAsObject(TargetActorKeyName, Target);
		Blackboard->SetValueAsFloat(DistanceKeyName, Distance);
		// 够不够得着：行为树据此决定"直接放招"还是"先挪进射程"
		Blackboard->SetValueAsBool(InRangeKeyName, Distance <= Boss->AttackRange);

		// ===== 保险丝：不依赖行为树那一支，在射程内就直接喊放招 =====
		// 技能自己会挡（冷却 / 正在放别的 / 没站定 / 已死都会返回 false），
		// 所以这里每 0.25 秒无脑喊一次是安全的，也不会连着放。
		if (bAutoCastSkill)
		{
			Boss->ActivateBestAvailableSkill();
		}
	}

	// 诊断日志：每秒一行，能一眼看出「行为树到底跑没跑、有没有锁到玩家、距离多少」
	LogAccumulator += DeltaSeconds;
	if (LogAccumulator >= 1.f)
	{
		LogAccumulator = 0.f;

		// 朝向诊断：身体朝向 vs 实际移动方向，两者差得多就是"横移 / 拧着跑"
		const float BodyYaw = Boss->GetActorRotation().Yaw;
		const FVector Velocity = Boss->GetVelocity();
		const bool bIsMoving = Velocity.SizeSquared2D() > 100.f; // 100 = 10cm/s 的平方
		const float MoveYaw = bIsMoving ? Velocity.Rotation().Yaw : BodyYaw;

		// 身体是不是真的"盯着玩家"：这个角度该和身体朝向基本一致
		const FVector ToPlayer = Target ? (Target->GetActorLocation() - Boss->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
		const float PlayerYaw = ToPlayer.IsNearlyZero() ? BodyYaw : ToPlayer.Rotation().Yaw;

		// 再读一下 ABP_Boss 里的 Speed 变量：它要是一直是 0，动画就会一直停在 Idle，
		// 表现出来就是"人在地上滑着走、腿上没有跑步动作"
		float AnimSpeed = -1.f;
		if (USkeletalMeshComponent* MeshComp = Boss->GetMesh())
		{
			if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
			{
				if (const FDoubleProperty* SpeedProp = CastField<FDoubleProperty>(AnimInst->GetClass()->FindPropertyByName(TEXT("Speed"))))
				{
					AnimSpeed = static_cast<float>(SpeedProp->GetPropertyValue_InContainer(AnimInst));
				}
			}
		}

		UE_LOG(LogTemp, Log, TEXT("[Boss] 行为树在跑 | 目标=%s | 距离=%.0f | 阶段=%d | 血量=%.0f | 身体朝向=%.0f 玩家方向=%.0f 移动方向=%.0f 速度=%.0f 动画Speed=%.1f"),
			Target ? *Target->GetName() : TEXT("没有找到玩家"),
			Target ? Boss->GetDistanceTo(Target) : -1.f,
			Boss->GetCurrentPhase(),
			Boss->GetHealth(),
			BodyYaw, PlayerYaw, MoveYaw, Velocity.Size2D(), AnimSpeed);

		// 屏幕上直接看，不用翻日志
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(12345, 1.2f, FColor::Yellow,
				FString::Printf(TEXT("Boss 身体朝向=%.0f 玩家方向=%.0f 移动方向=%.0f 速度=%.0f 动画Speed=%.1f"), BodyYaw, PlayerYaw, MoveYaw, Velocity.Size2D(), AnimSpeed));
		}
	}
}

FString UBTService_BossPhase::GetStaticDescription() const
{
	return FString::Printf(TEXT("刷黑板：%s(阶段 1/2/3) / %s(玩家) / %s(距离) / %s(在射程内)"),
		*PhaseKeyName.ToString(), *TargetActorKeyName.ToString(), *DistanceKeyName.ToString(), *InRangeKeyName.ToString());
}
