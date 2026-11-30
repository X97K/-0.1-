// Boss 近战普攻（近距离时用）。
// 和玩家的普攻结构完全一样，只是"数字"和"归属"不同 —— 参数全在构造函数里填。
//
// 为什么不给 InputTag：Boss 的招式不是按键盘触发的，而是行为树的 BTTask 直接按技能句柄激活，
// 所以没有"输入槽"这个概念，InputTag 留空即可。
#pragma once

#include "CoreMinimal.h"
#include "MyGameplayAbility.h"
#include "MyBossMeleeAbility.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UMyBossMeleeAbility : public UMyGameplayAbility
{
	GENERATED_BODY()

public:
	UMyBossMeleeAbility();
};
