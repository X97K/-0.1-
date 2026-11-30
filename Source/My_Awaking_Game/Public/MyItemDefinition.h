// 物品定义（DataAsset）：一个资产 = 一种物品。
//
// 为什么做成 DataAsset 而不是枚举：
//   以后加草药、矿石、宝箱，只新建一个资产填字段，C++ 和背包都不用改。
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyItemDefinition.generated.h"

class UTexture2D;

UCLASS(BlueprintType)
class MY_AWAKING_GAME_API UMyItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * 物品 ID：任务 / 拾取按它匹配。
	 * 留空也能用 —— GetItemId() 会退回资产名，避免配表忘填导致任务永远完成不了。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "物品")
	FName ItemId;

	/** 背包里显示的名字 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "物品")
	FText DisplayName;

	/** 悬停说明 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "物品")
	FText Description;

	/** 图标（软引用：UI 用到时才加载，不在开局把所有图标都读进来） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "物品")
	TSoftObjectPtr<UTexture2D> Icon;

	/** 一格最多叠多少个（彼岸花填 99） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "物品", meta = (ClampMin = "1"))
	int32 MaxStackCount = 99;

	/** 取有效物品 ID：没填 ItemId 时退回资产名 */
	UFUNCTION(BlueprintPure, Category = "物品")
	FName GetItemId() const
	{
		return ItemId.IsNone() ? GetFName() : ItemId;
	}
};
