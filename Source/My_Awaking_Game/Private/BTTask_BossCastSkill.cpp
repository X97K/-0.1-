#include "BTTask_BossCastSkill.h"

#include "AIController.h"
#include "MyBossCharacter.h"

UBTTask_BossCastSkill::UBTTask_BossCastSkill()
{
	NodeName = TEXT("Boss 放技能");
}

EBTNodeResult::Type UBTTask_BossCastSkill::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	AMyBossCharacter* Boss = AIController ? Cast<AMyBossCharacter>(AIController->GetPawn()) : nullptr;
	if (!Boss)
	{
		return EBTNodeResult::Failed;
	}

	const bool bActivated = Boss->ActivateBestAvailableSkill();
	UE_LOG(LogTemp, Log, TEXT("[Boss] 放技能 -> %s"), bActivated ? TEXT("放出来了") : TEXT("失败（全在冷却 / 正在放别的 / 没站定 / 已死）"));
	return bActivated ? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
}

FString UBTTask_BossCastSkill::GetStaticDescription() const
{
	return TEXT("放一个当前阶段可用的 Boss 招式（优先级：三阶段 > 二阶段 > 一阶段）");
}
