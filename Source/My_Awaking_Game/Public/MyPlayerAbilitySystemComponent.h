// 玩家专属的能力系统组件。
// 这里放「按输入标签授予 / 激活 / 回收技能」这一层——
// 为什么必须在 C++：引擎里 FGameplayAbilitySpec::DynamicAbilityTags 是裸 UPROPERTY()，
// 蓝图读写不了，所以"给技能打输入标签"这件事只能在 C++ 做。
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "GameplayTagContainer.h"
#include "MyPlayerAbilitySystemComponent.generated.h"

class UGameplayAbility;
class UMyGameplayAbility;
struct FGameplayAbilitySpec;

UCLASS()
class MY_AWAKING_GAME_API UMyPlayerAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	/**
	 * 授予一个技能，并给它的规格打上输入标签（例如 Input.Skill.Talent）。
	 * 以后按标签激活时，就是靠这个标签找到它。
	 */
	UFUNCTION(BlueprintCallable, Category = "GAS|Input")
	FGameplayAbilitySpecHandle GiveAbilityWithInputTag(TSubclassOf<UGameplayAbility> AbilityClass, FGameplayTag InputTag, int32 Level = 1);

	/** 找到带该输入标签的技能并激活；找到并激活成功返回 true */
	UFUNCTION(BlueprintCallable, Category = "GAS|Input")
	bool TryActivateAbilityByInputTag(FGameplayTag InputTag);

	/**
	 * 回收带该输入标签的全部技能。
	 * 用途：重新觉醒换天赋前先清掉旧的，否则同一个输入槽上挂两个技能 → 一次按键触发两个且不报错。
	 */
	UFUNCTION(BlueprintCallable, Category = "GAS|Input")
	void ClearAbilitiesByInputTag(FGameplayTag InputTag);

	// ===== 技能栏 UI 用的查询（全是只读，UI 每帧随便调）=====
	//
	// 为什么放 C++：FGameplayAbilitySpec::DynamicAbilityTags 蓝图读不了，
	//   而"这个输入槽上现在装的是哪个技能"正好只能从这里查。
	//   UI 拿到技能类后去读它的 CDO（图标 / 名字 / 简介），以及查冷却。

	/** 按输入槽取当前装的技能类（UI 用它读图标/名字/简介）；该槽没技能则返回 nullptr */
	UFUNCTION(BlueprintPure, Category = "GAS|UI")
	TSubclassOf<UMyGameplayAbility> GetAbilityClassForInputTag(FGameplayTag InputTag) const;

	/** 按输入槽查冷却还剩几秒；0 = 没在冷却（也不代表一定能放，只是不卡冷却） */
	UFUNCTION(BlueprintPure, Category = "GAS|UI")
	float GetCooldownRemainingForInputTag(FGameplayTag InputTag) const;

	/**
	 * 按输入槽查冷却进度 0~1：1 = 刚按下，0 = 冷却好了。
	 * 技能栏那个转圈/灰罩的 Percent 直接接这个，蓝图里不用做除法。
	 * 除零保护在 C++ 里做了（没在冷却时返回 0）。
	 */
	UFUNCTION(BlueprintPure, Category = "GAS|UI")
	float GetCooldownPercentForInputTag(FGameplayTag InputTag) const;
};
