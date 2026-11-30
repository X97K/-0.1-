#include "GE_Damage.h"

#include "ExecCalc_Damage.h"

UGE_Damage::UGE_Damage()
{
	// 一次性结算，不留持续时长
	DurationPolicy = EGameplayEffectDurationType::Instant;

	// 伤害数值不写死在 GE 里，交给 UExecCalc_Damage 现场算（攻击力 × 倍率 − 防御）
	FGameplayEffectExecutionDefinition ExecutionDef;
	ExecutionDef.CalculationClass = UExecCalc_Damage::StaticClass();
	Executions.Add(ExecutionDef);
}
