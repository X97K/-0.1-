// 行为树 Service：Boss 阶段检测 + 寻敌。
// 干什么：
//   每隔一小段时间看一眼 Boss 的血量，把它处于第 1 / 2 / 3 阶段写进黑板；
//   顺带把"打谁（TargetActor）"、"离多远（DistanceToTarget）"、"够不够得着（bInRange）"也刷进黑板 ——
//   于是行为树里用内置的「Blackboard 条件」装饰器就能分流，不用自己写装饰器，也不用给关卡装 NavMesh；
//   同时在"半血"这个点上喊一声狂暴（血线把关在 AMyBossCharacter::ApplyEnrage 里，重复喊没有副作用）。
//
// 为什么用 Service 而不是 Decorator：
//   这是"持续往下刷状态给黑板用"，行为树后面拿黑板上的这些键分流，
//   属于典型的 Service 用法。
#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_BossPhase.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UBTService_BossPhase : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_BossPhase();

	/** 阶段号写到黑板哪个整数键上。行为树用它分流（1 / 2 / 3） */
	UPROPERTY(EditAnywhere, Category = "Boss")
	FName PhaseKeyName = TEXT("BossPhase");

	/** 打谁：把玩家写到这个对象键上（黑板里键的类型要选 Object -> Actor）。默认 TargetActor */
	UPROPERTY(EditAnywhere, Category = "Boss")
	FName TargetActorKeyName = TEXT("TargetActor");

	/** 离目标多远：写到这个浮点键上，行为树用内置的距离装饰器读它。默认 DistanceToTarget */
	UPROPERTY(EditAnywhere, Category = "Boss")
	FName DistanceKeyName = TEXT("DistanceToTarget");

	/** 够不够得着：写到这个布尔键上（true = 在射程内，可以直接放招）。默认 bInRange */
	UPROPERTY(EditAnywhere, Category = "Boss")
	FName InRangeKeyName = TEXT("bInRange");

	/**
	 * 保险丝：Service 每 0.25 秒跑一次，只要「在射程内 + 没死」就顺手喊一声放招。
	 *
	 * 为什么要这一条：
	 *   放招本来应该由行为树里那个「Boss 放技能」Task 负责，但那一支只要有一点没接对
	 *   （节点用的是蓝图子类、装饰器键名写错、资产没保存……），整条链路会**静默失效** ——
	 *   日志里连一行都没有，非常难查。有这个兜底，Boss 至少一定会有动作。
	 *   技能自己有冷却 + "正在放别的"互斥，所以这里高频喊也不会连着放。
	 *
	 * 行为树那边接好、想让放招完全交给行为树时，把这个勾去掉即可。
	 */
	UPROPERTY(EditAnywhere, Category = "Boss")
	bool bAutoCastSkill = true;

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	virtual FString GetStaticDescription() const override;

private:
	// 只用来节流日志：攒够 1 秒才打一行，否则每 0.25 秒一行会刷屏
	float LogAccumulator = 0.f;
};
