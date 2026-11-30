// 行为树 Task：Boss 放技能。
// 转手喊 Boss「放一个当前阶段可用的招式」——具体放哪个由 MyBossCharacter::ActivateBestAvailableSkill 决定，
// 优先级是 三阶段技能 > 二阶段技能 > 一阶段技能，全在冷却时返回失败让行为树下一拍再试。
// 想加技能：只往 BP_Boss 的招式表数组里加一项，这个 Task 不用动。
#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_BossCastSkill.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UBTTask_BossCastSkill : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_BossCastSkill();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual FString GetStaticDescription() const override;
};
