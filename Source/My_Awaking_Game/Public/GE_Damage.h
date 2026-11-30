// 伤害效果（C++ 版，编辑器里不需要同名蓝图资产）。
// 作用：一次"施加伤害"的容器；真正的数值由 UExecCalc_Damage 现场算。
// 为什么倍率走 SetByCaller：这样一个 UGE_Damage 就能服务所有技能，
// 以后加技能只改技能类里的 DamageMultiplier，不用再造 GE。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_Damage.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_Damage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_Damage();
};
