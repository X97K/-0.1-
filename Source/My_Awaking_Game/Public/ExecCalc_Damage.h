// 伤害计算器（Execution Calculation）。
// 为什么需要它：伤害公式要同时读"施法者的攻击力"和"被打者的防御力"，
// 普通 Modifier 只能读一个属性，读不到对面，所以必须用 Execution。
//
// 公式（可改，改这一个地方就行）：
//     最终伤害 = max(1, 施法者攻击力 × 技能倍率 − 目标防御力)
//     倍率由技能从 SetByCaller 写进来（Data.DamageMultiplier），没写就按 1.0 算。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "ExecCalc_Damage.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UExecCalc_Damage : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UExecCalc_Damage();

	virtual void Execute_Implementation(
		const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
