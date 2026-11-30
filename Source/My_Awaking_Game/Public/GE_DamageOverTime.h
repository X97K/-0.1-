// 固定值持续伤害：每 1 秒扣一次固定血，持续 N 秒。
//   Data.FlatDamage  每次扣多少（施加方传负数，如 -50）
//   Data.Duration    持续秒数
// 土属性「每秒 50 点，持续 10 秒」用的就是它。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_DamageOverTime.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_DamageOverTime : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_DamageOverTime();
};
