// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "PlayerAbilitySystemAttributeSet.generated.h"

// 给每个属性自动生成 Get/Set/Init 辅助函数（GAS 的标准写法）
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * 属性容器：玩家和 Boss 共用同一个类。
 * 这里只负责「存值」，数值从哪来由 GE_InitAttributes 从 BP_MyGameInstance 的 Final* 搬进来。
 * 注意：不要在这里再乘一次天赋系数，否则数值会失控。
 */
UCLASS(BlueprintType)
class MY_AWAKING_GAME_API UPlayerAbilitySystemAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	// 构造函数里只是把「攻击速度」的默认值设成 1.0（其它属性靠 GE 灌，见 GE_InitAttributes）
	UPlayerAbilitySystemAttributeSet();

	// 当前生命
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, Health)

	// 生命上限
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, MaxHealth)

	// 当前蓝量
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Mana;
	ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, Mana)

	// 蓝量上限
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData MaxMana;
	ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, MaxMana)

	// 攻击力
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Attack;
	ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, Attack)

	// 防御力
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Defense;
	ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, Defense)

	/**
	 * 攻击速度倍率。默认 1.0 = 原速。
	 * 谁在用它：技能基类 UMyGameplayAbility 会拿它去缩放「蒙太奇播放速度」和「命中结算延迟」，
	 *          也就是 Boss 狂暴那个「攻速双倍」（狂暴 GE 里把它乘到 2）。
	 * 注意：它是倍率不是绝对值，所以千万别初始化成 0，否则除零。
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData AttackSpeed;
	ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, AttackSpeed)

	// 本次伤害的临时载体（伤害型 GE 用 SetByCaller 写进来，Execution 再读走）
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Damage;
	ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, Damage)

	/**
	 * 属性被改动前的取值范围夹持。
	 * 生命 / 蓝量夹在 [0, 各自上限]，避免伤害把血量打成负数、或治疗超上限。
	 */
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
};
