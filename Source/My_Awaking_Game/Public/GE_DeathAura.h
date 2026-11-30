// 死亡气息（C++ 版，编辑器里不需要同名蓝图资产）。
// 作用：挂在玩家身上、一直挂着（Infinite），每 1 秒掉 0.1% 最大生命。
//
// 为什么"掉 0.1%"用「按属性取百分比」而不是写死数值：
//   数值不写死，"最大生命"取的是目标自己身上的 MaxHealth，
//   玩家血量被天赋/职业改过之后，掉血比例依然是准的 0.1%。
//
// 为什么用 GE 自己的周期而不是 C++ 定时器：
//   这里的周期就是"每 1 秒掉一次"，是纯粹的持续掉血，交给 GE 的 Period 最省事；
//   而那 180 秒的"到点直接死"是另一回事，刻意用 C++ 定时器做（见 AMyBossCharacter）。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_DeathAura.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_DeathAura : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_DeathAura();
};
