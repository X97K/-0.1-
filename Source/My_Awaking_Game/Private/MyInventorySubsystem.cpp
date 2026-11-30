#include "MyInventorySubsystem.h"

#include "MyItemDefinition.h"

void UMyInventorySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 固定格子在初始化时一次摆好：SlotIndex 从此不变，UI 可以直接按它摆位置
	Slots.Empty();
	Slots.SetNum(MaxSlots);
	for (int32 Index = 0; Index < MaxSlots; ++Index)
	{
		Slots[Index].SlotIndex = Index;
	}
}

int32 UMyInventorySubsystem::AddItem(UMyItemDefinition* Item, int32 Count)
{
	if (!Item || Count <= 0)
	{
		return 0;
	}

	const int32 MaxStack = FMath::Max(1, Item->MaxStackCount);
	int32 Remaining = Count;

	// 第一步：先往已有的同种物品堆里补，省格子
	for (FMyItemStack& Stack : Slots)
	{
		if (Remaining <= 0)
		{
			break;
		}
		if (Stack.ItemDefinition == Item && Stack.Count > 0 && Stack.Count < MaxStack)
		{
			const int32 AddAmount = FMath::Min(Remaining, MaxStack - Stack.Count);
			Stack.Count += AddAmount;
			Remaining -= AddAmount;
		}
	}

	// 第二步：还有剩的，找空格放
	for (FMyItemStack& Stack : Slots)
	{
		if (Remaining <= 0)
		{
			break;
		}
		if (Stack.IsEmpty())
		{
			const int32 AddAmount = FMath::Min(Remaining, MaxStack);
			Stack.ItemDefinition = Item;
			Stack.Count = AddAmount;
			Remaining -= AddAmount;
		}
	}

	const int32 Added = Count - Remaining;
	if (Added > 0)
	{
		OnInventoryChanged.Broadcast();
	}
	else
	{
		// 一格都放不下 = 纳戒满：由拾取物提示，这里只打一行日志方便排查
		UE_LOG(LogTemp, Log, TEXT("[背包] 已满（%d 格），放不下：%s × %d"), MaxSlots, *Item->GetName(), Count);
	}
	return Added;
}

int32 UMyInventorySubsystem::RemoveItem(UMyItemDefinition* Item, int32 Count)
{
	if (!Item || Count <= 0)
	{
		return 0;
	}

	int32 Remaining = Count;

	// 从后往前扣：先把后面没满的格子扣空，再动前面的，格子回收得更整齐
	for (int32 Index = Slots.Num() - 1; Index >= 0 && Remaining > 0; --Index)
	{
		FMyItemStack& Stack = Slots[Index];
		if (Stack.ItemDefinition != Item || Stack.Count <= 0)
		{
			continue;
		}

		const int32 TakeAmount = FMath::Min(Remaining, Stack.Count);
		Stack.Count -= TakeAmount;
		Remaining -= TakeAmount;

		if (Stack.Count <= 0)
		{
			Stack.Count = 0;
			Stack.ItemDefinition = nullptr;
		}
	}

	const int32 Removed = Count - Remaining;
	if (Removed > 0)
	{
		OnInventoryChanged.Broadcast();
	}
	return Removed;
}

int32 UMyInventorySubsystem::GetCount(UMyItemDefinition* Item) const
{
	if (!Item)
	{
		return 0;
	}

	int32 Total = 0;
	for (const FMyItemStack& Stack : Slots)
	{
		if (Stack.ItemDefinition == Item)
		{
			Total += Stack.Count;
		}
	}
	return Total;
}

int32 UMyInventorySubsystem::GetCountByItemId(FName ItemId) const
{
	if (ItemId.IsNone())
	{
		return 0;
	}

	int32 Total = 0;
	for (const FMyItemStack& Stack : Slots)
	{
		if (Stack.ItemDefinition && Stack.ItemDefinition->GetItemId() == ItemId)
		{
			Total += Stack.Count;
		}
	}
	return Total;
}

UMyItemDefinition* UMyInventorySubsystem::FindItemById(FName ItemId) const
{
	if (ItemId.IsNone())
	{
		return nullptr;
	}

	for (const FMyItemStack& Stack : Slots)
	{
		if (Stack.ItemDefinition && Stack.ItemDefinition->GetItemId() == ItemId)
		{
			return Stack.ItemDefinition;
		}
	}
	return nullptr;
}

TArray<FMyItemStack> UMyInventorySubsystem::GetSlots() const
{
	return Slots;
}

bool UMyInventorySubsystem::IsFull() const
{
	// 还有任何一个空格就不算满
	for (const FMyItemStack& Stack : Slots)
	{
		if (Stack.IsEmpty())
		{
			return false;
		}
	}
	return true;
}

void UMyInventorySubsystem::ClearAll()
{
	for (FMyItemStack& Stack : Slots)
	{
		Stack.ItemDefinition = nullptr;
		Stack.Count = 0;
	}

	OnInventoryChanged.Broadcast();
}

void UMyInventorySubsystem::RestoreSlots(const TArray<FMyItemStack>& InSlots)
{
	// 先重置成 25 个空格，SlotIndex 重新摆好（不盲信存档里的下标）
	Slots.Empty();
	Slots.SetNum(MaxSlots);
	for (int32 Index = 0; Index < MaxSlots; ++Index)
	{
		Slots[Index].SlotIndex = Index;
	}

	for (const FMyItemStack& Saved : InSlots)
	{
		if (Saved.IsEmpty())
		{
			continue;
		}

		int32 TargetIndex = Saved.SlotIndex;

		// 下标越界 / 已被占：退回第一个空格；一个空格都没有就停止（不会撑爆 25 格）
		if (!Slots.IsValidIndex(TargetIndex) || !Slots[TargetIndex].IsEmpty())
		{
			TargetIndex = Slots.IndexOfByPredicate(
				[](const FMyItemStack& Stack) { return Stack.IsEmpty(); });
		}
		if (!Slots.IsValidIndex(TargetIndex))
		{
			break;
		}

		Slots[TargetIndex].ItemDefinition = Saved.ItemDefinition;
		Slots[TargetIndex].Count = FMath::Clamp(
			Saved.Count, 1, FMath::Max(1, Saved.ItemDefinition->MaxStackCount));
	}

	OnInventoryChanged.Broadcast();

	UE_LOG(LogTemp, Log, TEXT("[背包] 读档恢复完成（%d 格）"), Slots.Num());
}

void UMyInventorySubsystem::AddGold(int32 Delta)
{
	if (Delta <= 0)
	{
		return;
	}

	Gold += Delta;
	OnGoldChanged.Broadcast(Gold);

	UE_LOG(LogTemp, Log, TEXT("[金钱] +%d，当前 %d"), Delta, Gold);
}

bool UMyInventorySubsystem::SpendGold(int32 Amount)
{
	if (Amount <= 0 || Gold < Amount)
	{
		return false;
	}

	Gold -= Amount;
	OnGoldChanged.Broadcast(Gold);

	UE_LOG(LogTemp, Log, TEXT("[金钱] -%d，当前 %d"), Amount, Gold);
	return true;
}

void UMyInventorySubsystem::RestoreGold(int32 InGold)
{
	Gold = FMath::Max(0, InGold);
	OnGoldChanged.Broadcast(Gold);

	UE_LOG(LogTemp, Log, TEXT("[金钱] 读档恢复：%d"), Gold);
}

void UMyInventorySubsystem::SetLastStipendMonth(const FString& InMonth)
{
	LastStipendMonth = InMonth;

	UE_LOG(LogTemp, Log, TEXT("[月补] 领取月份记录：%s"), *LastStipendMonth);
}
