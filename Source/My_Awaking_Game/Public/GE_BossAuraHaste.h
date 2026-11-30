// Boss 中距离技能「蚀灵魔瘴」用的「死亡气息加速」：让气息掉血速率翻倍。
// 
// 怎么理解"翻倍"：玩家身上的 GE_DeathAura 是每 10 秒掉 1% 最大生命，周期写在 GE 里改不了；
// 所以这里不直接改那条 GE，而是额外挂一条"每 5 秒掉 1%"的短时效果——
// 两者叠加后，玩家这段时间实际就是"每 5 秒掉 1%"，速率翻倍。
// 时长 10 秒、周期 5 秒、不在施加瞬间结算 → 正好 2 跳（额外掉 2%）。
//
// 时长走 SetByCaller(Data.Duration)，和 GE_BossDoTPercent 一个套路，技能里传 10 秒。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_BossAuraHaste.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_BossAuraHaste : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_BossAuraHaste();
};
