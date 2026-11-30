// 冷却效果（C++ 版，编辑器里不需要同名蓝图资产）。
// 设计：所有技能共用这一个 GE，区别只在"时长"和"挂哪个冷却标签"：
//     时长        -> 施加方通过 SetByCaller(Data.CooldownDuration) 传进来；
//     冷却标签    -> 施加方通过 FGameplayEffectSpec::DynamicGrantedTags 挂上去。
// 这样以后加技能不用再新建冷却 GE。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_Cooldown.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_Cooldown : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_Cooldown();
};
