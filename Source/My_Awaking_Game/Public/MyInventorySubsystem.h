// 背包 / 纳戒：固定 5 × 5 = 25 格，跨关卡活着，所以放 GameInstance 子系统。
//
// 为什么不是蓝图的变量：切关卡会丢；而且任务系统要查"你有几颗彼岸花"。
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MyInventoryTypes.h"
#include "MyInventorySubsystem.generated.h"

class UMyItemDefinition;

/** 背包变化：UI 绑这个刷新 25 个格子 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMyInventoryChanged);

/** 金钱变化：UI 绑这个实时刷新显示 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMyGoldChanged, int32, NewGold);

UCLASS()
class MY_AWAKING_GAME_API UMyInventorySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/**
	 * 加物品。
	 * 先补已有堆，再占空格；返回"实际加进去多少"。
	 * 返回 0 = 一格都塞不下（纳戒满），调用方（拾取物）应当**不销毁自己**并提示。
	 */
	UFUNCTION(BlueprintCallable, Category = "背包")
	int32 AddItem(UMyItemDefinition* Item, int32 Count = 1);

	/** 扣物品，返回实际扣掉多少 */
	UFUNCTION(BlueprintCallable, Category = "背包")
	int32 RemoveItem(UMyItemDefinition* Item, int32 Count = 1);

	/** 某种物品一共有多少个 */
	UFUNCTION(BlueprintPure, Category = "背包")
	int32 GetCount(UMyItemDefinition* Item) const;

	/** 按物品 ID 数数量（任务系统用） */
	UFUNCTION(BlueprintPure, Category = "背包")
	int32 GetCountByItemId(FName ItemId) const;

	/** 按物品 ID 找到物品定义（任务结算回收花时用） */
	UFUNCTION(BlueprintPure, Category = "背包")
	UMyItemDefinition* FindItemById(FName ItemId) const;

	/** 给 UI 拉一份 25 格快照（含空格的 SlotIndex，UI 按它摆位置） */
	UFUNCTION(BlueprintPure, Category = "背包")
	TArray<FMyItemStack> GetSlots() const;

	/** 是不是 25 格全满了 */
	UFUNCTION(BlueprintPure, Category = "背包")
	bool IsFull() const;

	/** 格子总数（现在是 25，以后改 MaxSlots 一个数就行） */
	UFUNCTION(BlueprintPure, Category = "背包")
	int32 GetMaxSlots() const
	{
		return MaxSlots;
	}

	/** 清空（重开流程用） */
	UFUNCTION(BlueprintCallable, Category = "背包")
	void ClearAll();

	/** 读档用：整体覆盖 25 格（保留存档里每件物品原来的格子位置） */
	UFUNCTION(BlueprintCallable, Category = "背包")
	void RestoreSlots(const TArray<FMyItemStack>& InSlots);

	// ===== 金钱（龙币）=====

	/** 当前有多少龙币 */
	UFUNCTION(BlueprintPure, Category = "背包|金钱")
	int32 GetGold() const
	{
		return Gold;
	}

	/** 加钱（任务奖励 / 拾取金币）；负数会被忽略 */
	UFUNCTION(BlueprintCallable, Category = "背包|金钱")
	void AddGold(int32 Delta);

	/** 花钱：钱够就扣并返回 true；不够返回 false，不扣 */
	UFUNCTION(BlueprintCallable, Category = "背包|金钱")
	bool SpendGold(int32 Amount);

	/** 读档用 */
	UFUNCTION(BlueprintCallable, Category = "背包|金钱")
	void RestoreGold(int32 InGold);

	/** 上次领取月补的月份（"2026-11"）。空 = 从没领过 */
	UFUNCTION(BlueprintPure, Category = "背包|金钱")
	const FString& GetLastStipendMonth() const
	{
		return LastStipendMonth;
	}

	/** 领取月补后写入当前月份 */
	UFUNCTION(BlueprintCallable, Category = "背包|金钱")
	void SetLastStipendMonth(const FString& InMonth);

	UPROPERTY(BlueprintAssignable, Category = "背包|金钱")
	FOnMyGoldChanged OnGoldChanged;

	/** 固定 5 × 5 = 25 格 */
	static const int32 MaxSlots = 25;

	UPROPERTY(BlueprintAssignable, Category = "背包")
	FOnMyInventoryChanged OnInventoryChanged;

private:
	/** 25 个格子，初始化时就摆好，SlotIndex 固定不变 */
	UPROPERTY()
	TArray<FMyItemStack> Slots;

	/** 龙币 */
	UPROPERTY()
	int32 Gold = 0;

	/** 上次领取月补的月份（"2026-11"） */
	UPROPERTY()
	FString LastStipendMonth;
};
