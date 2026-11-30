// 大招：半血以下斩杀全场（支持"队友伤害"开关）。
//
// 规则：
//   目标当前生命 / 最大生命 低于 ExecuteHealthThreshold（默认 0.5）-> 直接清空生命（斩杀，不走防御计算）；
//   否则 -> 按普通伤害结算（DamageMultiplier 倍率）。
//   带 State.Team.Ally 标签的自己人，只有把 bCanHitAllies 打开才会被卷进来。
//
// 想改成"只斩杀、高血量的完全不打"：把 ExecuteHit() 里 else 那两行删掉即可。
#pragma once

#include "CoreMinimal.h"
#include "MyGameplayAbility.h"
#include "MyUltimateAbility.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UMyUltimateAbility : public UMyGameplayAbility
{
	GENERATED_BODY()

public:
	UMyUltimateAbility();

	/** 斩杀线：目标当前生命 ÷ 最大生命 低于这个比例 -> 直接斩杀 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Ultimate", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ExecuteHealthThreshold = 0.5f;

protected:
	virtual void ExecuteHit() override;
};
