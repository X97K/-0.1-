#include "BTTask_BossMelee.h"

#include "AIController.h"
#include "MyBossCharacter.h"

UBTTask_BossMelee::UBTTask_BossMelee()
{
	// 行为树编辑器里显示的名字
	NodeName = TEXT("Boss 近战普攻");
}

EBTNodeResult::Type UBTTask_BossMelee::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	AMyBossCharacter* Boss = AIController ? Cast<AMyBossCharacter>(AIController->GetPawn()) : nullptr;
	if (!Boss)
	{
		return EBTNodeResult::Failed;
	}

	// 放不出来（在冷却 / 正在放别的技能 / 已经死了）就报失败，
	// 行为树这一支会走失败分支，下一个循环再试。
	const bool bActivated = Boss->ActivateMeleeAbility();
	UE_LOG(LogTemp, Log, TEXT("[Boss] 近战普攻 -> %s"), bActivated ? TEXT("放出来了") : TEXT("失败（冷却中 / 正在放别的 / 已死）"));
	return bActivated ? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
}

FString UBTTask_BossMelee::GetStaticDescription() const
{
	return TEXT("放一次 Boss 近战普攻（技能定义在 C++ 里）");
}
