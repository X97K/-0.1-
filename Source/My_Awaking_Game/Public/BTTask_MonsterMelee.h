// 行为树节点：让怪打一下。
// 够不着就返回 Failed（父节点的 Sequence 会接着跑 Move To 去追），够得着就出手。
#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_MonsterMelee.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UBTTask_MonsterMelee : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_MonsterMelee();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
