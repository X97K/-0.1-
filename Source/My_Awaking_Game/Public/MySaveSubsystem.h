// 存读档的入口：蓝图只需要调 SaveToSlot / LoadFromSlot，剩下的打包/解包都在 C++ 里。
//
// 为什么放 GameInstanceSubsystem：
//   存档要读的是等级 / 背包 / 任务这些跨关卡数据，它们全挂在 GameInstance 下面；
//   放这里拿它们不用 Cast，也不会随关卡销毁。
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MySaveSubsystem.generated.h"

class UMySaveGame;

UCLASS()
class MY_AWAKING_GAME_API UMySaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * 存档到指定槽。
	 * 槽名随便起（"AutoSave" / "Slot1"…），同一个槽再存一次会覆盖。
	 * 返回 false = 写盘失败（目录没权限 / 槽名为空）。
	 */
	UFUNCTION(BlueprintCallable, Category = "存档")
	bool SaveToSlot(const FString& SlotName);

	/**
	 * 从指定槽读档。
	 * 只负责"把数据搬回各子系统 + 记下出生位置"，**不负责换关卡**：
	 * 换图由蓝图接着调 OpenLevel(GetLoadedLevelName())，这样你想加"读档动画"也插得进去。
	 * 返回 false = 槽不存在 / 存档类型不对。
	 */
	UFUNCTION(BlueprintCallable, Category = "存档")
	bool LoadFromSlot(const FString& SlotName);

	UFUNCTION(BlueprintPure, Category = "存档")
	bool DoesSlotExist(const FString& SlotName) const;

	UFUNCTION(BlueprintCallable, Category = "存档")
	bool DeleteSlot(const FString& SlotName);

	/** 刚读出来的存档在哪个关卡（读档成功后用它 OpenLevel） */
	UFUNCTION(BlueprintPure, Category = "存档")
	FName GetLoadedLevelName() const;

	/** 刚读出来的存档里有没有玩家坐标（没有就不用管位置） */
	UFUNCTION(BlueprintPure, Category = "存档")
	bool HasLoadedPlayerTransform() const
	{
		return bHasLoadedTransform;
	}

private:
	/** 最近一次读出来的存档（蓝图想额外读字段时也能用） */
	UPROPERTY()
	TObjectPtr<UMySaveGame> LoadedSave;

	bool bHasLoadedTransform = false;

	/** 把当前世界的数据打包成一个 SaveGame 对象 */
	UMySaveGame* BuildSaveObject();
};
