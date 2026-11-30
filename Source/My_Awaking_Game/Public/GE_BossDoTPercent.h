// Boss 中距离技能用的「百分比持续掉血」：每秒扣 3% 最大生命，持续 N 秒，无视防御。
// 百分比写在 GE 里（AttributeBased：目标 MaxHealth × -0.03），所以不需要 SetByCaller。
// 时长走 SetByCaller(Data.Duration)；施加瞬间先扣第一下。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_BossDoTPercent.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_BossDoTPercent : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_BossDoTPercent();
};
