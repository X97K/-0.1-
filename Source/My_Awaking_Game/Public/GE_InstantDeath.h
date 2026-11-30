// 致死效果（C++ 版，编辑器里不需要同名蓝图资产）。
// 作用：一次性把当前生命清成 0。
// 谁在用：Boss 的 180 秒倒计时到点，对玩家施加它 —— "三分钟内没打死 Boss，玩家直接死"。
//
// 为什么不写成"掉超大一格血"：致死就是"归零"，用 Override 语义最直白，
// 不管目标有多少血、有多少护盾加成都一样是死。
// （生命的 [0, 上限] 夹持在 UPlayerAbilitySystemAttributeSet::PreAttributeChange 里，所以归零不会被弹回去。）
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_InstantDeath.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_InstantDeath : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_InstantDeath();
};
