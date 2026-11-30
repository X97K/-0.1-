// 「加速死亡气息」：一阶段技能给玩家叠的那层强化。
// 作用：每 1 秒掉 5% 最大生命，持续 N 秒（N 由技能的 TargetDoTDuration 通过 SetByCaller 传）。
//
// 和 GE_DeathAura 的关系是「叠加」：基础气息照旧每秒 0.1%，
// 这个只是临时往上加一层高强度的腐蚀，时间一到自己消失。
//
// 为什么单独做一个 GE 而不是改 GE_DeathAura 的数值：
//   基础气息是常驻的，改它会让 Boss 一开局就把玩家耗死；
//   加速只应该在 Boss 放技能时短时间出现，所以必须是"有时长"的效果。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_BossAuraAccel.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_BossAuraAccel : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_BossAuraAccel();
};
