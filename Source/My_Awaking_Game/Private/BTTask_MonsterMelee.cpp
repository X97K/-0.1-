#include "BTTask_MonsterMelee.h"

#include "AIController.h"
#include "MyMonsterCharacter.h"

UBTTask_MonsterMelee::UBTTask_MonsterMelee()
{
	NodeName = TEXT("怪物近战");
}

EBTNodeResult::Type UBTTask_MonsterMelee::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	AMyMonsterCharacter* Monster = AIController ? Cast<AMyMonsterCharacter>(AIController->GetPawn()) : nullptr;
	if (!Monster || Monster->IsDead())
	{
		return EBTNodeResult::Failed;
	}

	// 够不着就失败，让序列里的 Move To 去追
	if (!Monster->IsTargetInAttackRange())
	{
		return EBTNodeResult::Failed;
	}

	// 站定出招：冷却中 / 还在跑 都会返回 false，这一帧就当"没打成"，下一轮再试
	return Monster->ActivateMeleeAbility() ? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
}
