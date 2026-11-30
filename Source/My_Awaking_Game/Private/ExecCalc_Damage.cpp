#include "ExecCalc_Damage.h"

#include "GameplayEffect.h"
#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"

namespace
{
	/**
	 * 要读哪些属性：攻击力取自"施法者"，防御力取自"被打的人"。
	 * bSnapshot=false 表示取当时的实时值（瞬时伤害用实时值最直观）。
	 */
	struct FDamageStatics
	{
		DECLARE_ATTRIBUTE_CAPTUREDEF(Attack);
		DECLARE_ATTRIBUTE_CAPTUREDEF(Defense);

		FDamageStatics()
		{
			DEFINE_ATTRIBUTE_CAPTUREDEF(UPlayerAbilitySystemAttributeSet, Attack, Source, false);
			DEFINE_ATTRIBUTE_CAPTUREDEF(UPlayerAbilitySystemAttributeSet, Defense, Target, false);
		}
	};

	// 全工程只建一次，避免每次结算都重新构造
	const FDamageStatics& GetDamageStatics()
	{
		static FDamageStatics Statics;
		return Statics;
	}
}

UExecCalc_Damage::UExecCalc_Damage()
{
	RelevantAttributesToCapture.Add(GetDamageStatics().AttackDef);
	RelevantAttributesToCapture.Add(GetDamageStatics().DefenseDef);
}

void UExecCalc_Damage::Execute_Implementation(
	const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();

	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float Attack = 0.f;
	float Defense = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(GetDamageStatics().AttackDef, EvalParams, Attack);
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(GetDamageStatics().DefenseDef, EvalParams, Defense);

	// 倍率由技能写进来；没写就走默认 1.0，保证任何情况下都有伤害
	const float Multiplier = FMath::Max(0.f, Spec.GetSetByCallerMagnitude(MyTags::Data_DamageMultiplier.GetTag(), false, 1.0f));

	// 固定伤害：不乘攻击力，直接加在最终伤害上（木材 60、玩家普攻 20）
	const float FlatDamage = FMath::Max(0.f, Spec.GetSetByCallerMagnitude(MyTags::Data_FlatDamage.GetTag(), false, 0.f));

	// 无视防御：两种来源都算 ——
	//   1) 技能自己开关（SetByCaller = 1）
	//   2) 身上带着 State.Buff.IgnoreDefense（金属性 buff 期间，期间所有伤害都无视防御）
	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const bool bIgnoreDefense =
		Spec.GetSetByCallerMagnitude(MyTags::Data_IgnoreDefense.GetTag(), false, 0.f) > 0.f ||
		(SourceTags && SourceTags->HasTag(MyTags::State_Buff_IgnoreDefense.GetTag()));

	// 百分比减伤：防御 100 就减一半，防御 300 就减四分之三，永远减不到 0。
	// 比"攻击 − 防御"更稳：双方数值差距再大也不会出现"打 1 点"或者"一下秒杀"。
	// 无视防御时减伤系数直接按 1 算，固定伤害本身也不吃减伤。
	const float Mitigation = bIgnoreDefense ? 1.f : 100.f / (100.f + FMath::Max(0.f, Defense));

	// 最终伤害取整：四舍五入到整数，扣血 / 飘字 / 日志统一不带小数点。
	// 只在结算出口取整一次，攻击力、倍率、防御这些中间值仍保留精度。
	const float RawDamage = FMath::Max(1.f, Attack * Multiplier * Mitigation + FlatDamage);
	const float FinalDamage = FMath::RoundToFloat(RawDamage);

	// 直接把负值加到目标的"当前生命"上。
	// 生命的下限（不能低于 0）在 UPlayerAbilitySystemAttributeSet::PreAttributeChange 里夹住。
	OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
		UPlayerAbilitySystemAttributeSet::GetHealthAttribute(),
		EGameplayModOp::Additive,
		-FinalDamage));

	// 诊断日志：每次结算打一行，能看出是谁打谁、攻击/防御/最终伤害各多少
	const AActor* SourceActor = ExecutionParams.GetSourceAbilitySystemComponent() ? ExecutionParams.GetSourceAbilitySystemComponent()->GetAvatarActor() : nullptr;
	const AActor* TargetActor = ExecutionParams.GetTargetAbilitySystemComponent() ? ExecutionParams.GetTargetAbilitySystemComponent()->GetAvatarActor() : nullptr;
	UE_LOG(LogTemp, Log, TEXT("[伤害] %s -> %s | 攻击=%.1f 倍率=%.1f 固定=%.1f 防御=%.1f 无视防御=%s 减伤=%.0f%% 最终=%.0f"),
		SourceActor ? *SourceActor->GetName() : TEXT("未知来源"),
		TargetActor ? *TargetActor->GetName() : TEXT("未知目标"),
		Attack, Multiplier, FlatDamage, Defense, bIgnoreDefense ? TEXT("是") : TEXT("否"), (1.f - Mitigation) * 100.f, FinalDamage);
}
