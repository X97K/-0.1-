// 通用攻击技能（所有人都会的那个技能，比如横扫）。
// 和普攻的区别只是"数字"：范围更大、打一片、倍率更高、冷却更长。
#pragma once

#include "CoreMinimal.h"
#include "MyGameplayAbility.h"
#include "MySharedAttackAbility.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UMySharedAttackAbility : public UMyGameplayAbility
{
	GENERATED_BODY()

public:
	UMySharedAttackAbility();
};
