// 背包用的纯数据类型。
//
// 一格一种物品、可堆叠；空格的表现是 ItemDefinition 为空、Count 为 0。
#pragma once

#include "CoreMinimal.h"
#include "MyInventoryTypes.generated.h"

class UMyItemDefinition;

/** 一个格子的内容 */
USTRUCT(BlueprintType)
struct FMyItemStack
{
	GENERATED_BODY()

	/** 这格放的是什么物品（空 = 这格没东西） */
	UPROPERTY(BlueprintReadOnly, Category = "背包")
	TObjectPtr<UMyItemDefinition> ItemDefinition = nullptr;

	/** 这格有几个 */
	UPROPERTY(BlueprintReadOnly, Category = "背包")
	int32 Count = 0;

	/** 第几格（0~24），UI 按这个下标摆格子，不用自己数 */
	UPROPERTY(BlueprintReadOnly, Category = "背包")
	int32 SlotIndex = INDEX_NONE;

	bool IsEmpty() const
	{
		return ItemDefinition == nullptr || Count <= 0;
	}
};
