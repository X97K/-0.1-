// 任务状态机：跨关卡活着（广场接、森林做），所以放 GameInstance 子系统。
//
// 为什么计时不用 FTimerHandle：
//   定时器是挂在 World 上的，一换关卡就没了。这里改成记"绝对时间戳"，
//   剩余时间随时算出来 —— 换关卡也照样准。
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MyQuestTypes.h"
#include "MyQuestSubsystem.generated.h"

class UMyQuestDefinition;
class UMyInventorySubsystem;
class UMyProgressionSubsystem;

/** 任务进度有变化（接 / 进度涨 / 结束）：追踪 UI 绑这个刷新 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMyQuestChanged);

/** 任务结束：结果 UI 绑这个（成功或失败都要弹） */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMyQuestFinished, EMyQuestState, Result);

UCLASS()
class MY_AWAKING_GAME_API UMyQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * 接任务。
	 * 拒绝的情况：已有任务在跑；这个任务做完过（且不是可重复任务）。
	 */
	UFUNCTION(BlueprintCallable, Category = "任务")
	bool StartQuest(UMyQuestDefinition* Quest);

	/**
	 * 上报进度（拾取物 / 击杀 / 到达时调用）。
	 * 只有 TargetId 对得上的目标才会涨；全部目标完成 -> 自动判成功。
	 */
	UFUNCTION(BlueprintCallable, Category = "任务")
	bool ReportProgress(FName TargetId, int32 Delta = 1);

	/**
	 * 结束任务（成功或失败）。
	 * 收集目标只要配了 bConsumeItemsOnFinish，成功/失败都会回收：
	 *   回收量 = min(背包数量, 目标需求) —— 不足全收，超量只收需求数量。
	 * 成功时：加成功经验、解锁称号；
	 * 失败时：只加保底经验。
	 * 两种情况都会记入"已完成"，以后不再可接。
	 */
	UFUNCTION(BlueprintCallable, Category = "任务")
	bool CompleteQuest(bool bSuccess);

	/**
	 * 交付当前任务（触发器 / NPC 调用）。
	 * 规则与 CompleteQuest 一致：不管收集多少都回收，不足也收。
	 * 判定：所有目标达标 -> 成功；否则 -> 失败（给保底经验）。
	 * 返回 false 的情况：没在进行任务 / 任务里没有收集目标 / 一个都没收集。
	 */
	UFUNCTION(BlueprintCallable, Category = "任务")
	bool TurnInQuest();

	/**
	 * 检查是否超时（限时任务）。
	 * 子系统没有 Tick，所以由追踪 UI 每帧（或每秒）调一次，超时就会自动判失败。
	 * 不限时 / 没在做任务时返回 false，不会有副作用。
	 */
	UFUNCTION(BlueprintCallable, Category = "任务")
	bool CheckTimeout();

	UFUNCTION(BlueprintPure, Category = "任务")
	UMyQuestDefinition* GetActiveQuest() const
	{
		return ActiveQuest;
	}

	/** 刚刚结束的那个任务（结果 UI 读它） */
	UFUNCTION(BlueprintPure, Category = "任务")
	UMyQuestDefinition* GetLastFinishedQuest() const
	{
		return LastFinishedQuest;
	}

	UFUNCTION(BlueprintPure, Category = "任务")
	EMyQuestState GetQuestState() const
	{
		return CurrentState;
	}

	UFUNCTION(BlueprintPure, Category = "任务")
	EMyQuestState GetLastResult() const
	{
		return LastResult;
	}

	UFUNCTION(BlueprintPure, Category = "任务")
	bool IsQuestActive() const
	{
		return CurrentState == EMyQuestState::Active && ActiveQuest != nullptr;
	}

	/** 这个任务是不是已经做完过（做完过就不能再接） */
	UFUNCTION(BlueprintPure, Category = "任务")
	bool IsQuestFinished(FName QuestId) const;

	/** 目标条数（进行中优先读当前任务，刚结束读上一个任务，方便结果 UI 显示） */
	UFUNCTION(BlueprintPure, Category = "任务")
	int32 GetObjectiveCount() const;

	UFUNCTION(BlueprintPure, Category = "任务")
	int32 GetObjectiveProgress(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "任务")
	int32 GetObjectiveRequiredCount(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "任务")
	bool IsObjectiveCompleted(int32 Index) const;

	/** 已用秒数 */
	UFUNCTION(BlueprintPure, Category = "任务")
	float GetElapsedSeconds() const;

	/** 还剩几秒；-1 = 不限时 */
	UFUNCTION(BlueprintPure, Category = "任务")
	float GetRemainingSeconds() const;

	/** 清空任务状态（重开流程用） */
	UFUNCTION(BlueprintCallable, Category = "任务")
	void ResetAll();

	/** 存档用：抓一份当前任务快照（任务子系统自己打包，存档系统不用管内部字段） */
	UFUNCTION(BlueprintPure, Category = "任务")
	FMyQuestSaveState CaptureSaveState() const;

	/** 读档用：把快照写回来（会广播一次 OnQuestChanged，追踪 UI 自动刷新） */
	UFUNCTION(BlueprintCallable, Category = "任务")
	void RestoreSaveState(const FMyQuestSaveState& InState);

	UPROPERTY(BlueprintAssignable, Category = "任务")
	FOnMyQuestChanged OnQuestChanged;

	UPROPERTY(BlueprintAssignable, Category = "任务")
	FOnMyQuestFinished OnQuestFinished;

private:
	UPROPERTY()
	TObjectPtr<UMyQuestDefinition> ActiveQuest;

	UPROPERTY()
	TObjectPtr<UMyQuestDefinition> LastFinishedQuest;

	/** 每个目标当前数量，下标和 ActiveQuest->Objectives 对齐 */
	TArray<int32> ObjectiveProgress;

	/** 接任务时的绝对时间 */
	FDateTime StartTime;

	EMyQuestState CurrentState = EMyQuestState::None;

	EMyQuestState LastResult = EMyQuestState::None;

	/** 做完过的任务 ID：不重接 */
	TSet<FName> FinishedQuestIds;

	/** 结果 UI 要读的"上一个任务"，避免 ActiveQuest 已经清空后读不到 */
	const UMyQuestDefinition* GetQueryQuest() const;

	bool AreAllObjectivesCompleted() const;

	/** 接任务时把"按背包现有数量算"的目标先填上进度 */
	void SyncInventoryObjectives();

	UMyInventorySubsystem* GetInventory() const;
	UMyProgressionSubsystem* GetProgression() const;
};
