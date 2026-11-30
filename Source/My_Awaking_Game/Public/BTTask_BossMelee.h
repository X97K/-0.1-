// 行为树 Task：Boss 近战普攻。
// 它自己不含任何数值 —— 只是转手去喊 Boss「放一次普攻」。
// 为什么做成这么薄：技能定义（伤害倍率、半径、冷却、蒙太奇）全在 C++ 技能类里，
//                   这里改不了也不用改，避免"资产里配一份、代码里配一份"两处对不上。
#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_BossMelee.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UBTTask_BossMelee : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_BossMelee();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual FString GetStaticDescription() const override;
};
