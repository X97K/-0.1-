// 攻速减益（木属性专用）：生效期间把目标的 AttackSpeed 乘下去。
// 数值走 SetByCaller(Data.BuffAttackScale)：-0.5 = 攻速 ×0.5（攻击频率减半）。
// 目前只有 Boss 会读 AttackSpeed（缩放蒙太奇与命中延迟），所以对玩家无副作用。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_DebuffAttackSpeed.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_DebuffAttackSpeed : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_DebuffAttackSpeed();
};
