// 三阶段技能「死亡凝视」：远程单体直伤 75 点，冷却 20 秒。
// 只填数字，流程全部继承 UMyGameplayAbility（冷却 -> 延迟 -> 结算 -> 结束）。
#pragma once

#include "CoreMinimal.h"
#include "MyGameplayAbility.h"
#include "MyBossStrikeAbility.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UMyBossStrikeAbility : public UMyGameplayAbility
{
	GENERATED_BODY()

public:
	UMyBossStrikeAbility();
};
