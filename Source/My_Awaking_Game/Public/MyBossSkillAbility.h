// Boss 一阶段技能「加速死亡气息」：远程给玩家叠一层每秒 5% 的腐蚀，冷却 15 秒。
// 只是"填数字"，流程全部继承 UMyGameplayAbility。
#pragma once

#include "CoreMinimal.h"
#include "MyGameplayAbility.h"
#include "MyBossSkillAbility.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UMyBossSkillAbility : public UMyGameplayAbility
{
	GENERATED_BODY()

public:
	UMyBossSkillAbility();
};
