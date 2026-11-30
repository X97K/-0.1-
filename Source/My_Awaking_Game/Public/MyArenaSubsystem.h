// 考核状态的唯一管家：这场打了多少只、打了多久、怎么结束的、成绩记下来没有。
//
// 为什么放 GameInstance 子系统：
//   考核是"进图开始、结算结束"，中间可能换关卡；子系统不随关卡销毁，数字不会丢。
//
// 为什么不在这里算档位（优异 / SSS …）：
//   档位阈值和资源文案都在蓝图的数据表里（DT_ExamTier / DT_AcademyTier），
//   加一档只要加一行表，不用重新编译 C++。这里只记"数字"。
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MyRunTypes.h"
#include "MyArenaSubsystem.generated.h"

/** 一场考核结束（清图 / 主动退出 / 玩家死亡）：结算 UI 绑这个，不用每帧轮询 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMyRunFinished, FMyRunResult, Result);

UCLASS()
class MY_AWAKING_GAME_API UMyArenaSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * 开始一场考核。进关卡之前（或关卡 BeginPlay）调一次。
	 * 拒绝的情况：正在跑另一场；考核类型是"无"。
	 * @param InRunMode   这场是大考（Exam）还是学府测验（Quiz）
	 * @param InTotalCount 这一场一共几只（顶部 "x / 21" 和"是否清图"都靠它）
	 */
	UFUNCTION(BlueprintCallable, Category = "考核")
	bool BeginRun(EMyRunMode InRunMode, int32 InTotalCount);

	/**
	 * 记一次击杀（怪物死亡时调）。
	 * 没在考核中就不计数，直接返回当前值 —— 平时打怪不会误记。
	 * 返回记完之后的总击杀数。
	 */
	UFUNCTION(BlueprintCallable, Category = "考核")
	int32 ReportKill(int32 Delta = 1);

	/**
	 * 结束这场考核并广播 OnRunFinished。
	 * 重复调用无效（第二次返回 false），所以"清图 / 按 Z / 玩家死亡"三条线都可以放心各调一次。
	 * 清图时是否延迟一点再结算，由蓝图自己控制（这里不延迟，方便你加动画缓冲）。
	 */
	UFUNCTION(BlueprintCallable, Category = "考核")
	bool FinishRun(EMyRunFinishReason Reason);

	/** 这一场的结果快照（没开始时是全 0 的空结构） */
	UFUNCTION(BlueprintPure, Category = "考核")
	FMyRunResult GetResult() const
	{
		return Result;
	}

	/** 已经开始过、还没结算 */
	UFUNCTION(BlueprintPure, Category = "考核")
	bool IsRunActive() const
	{
		return bRunActive;
	}

	/** 当前击杀数（顶部计数 UI 每帧读这个） */
	UFUNCTION(BlueprintPure, Category = "考核")
	int32 GetKillCount() const
	{
		return Result.KillCount;
	}

	/** 这一场一共几只 */
	UFUNCTION(BlueprintPure, Category = "考核")
	int32 GetTotalCount() const
	{
		return Result.TotalCount;
	}

	/**
	 * 已用秒数。
	 * 考核进行中 = 实时计算；已结束 = 冻结在结束那一刻（结算页显示的就是最终用时）。
	 */
	UFUNCTION(BlueprintPure, Category = "考核")
	float GetElapsedSeconds() const;

	/** 清掉"当前这一场"，成绩记录保留（重开流程 / 想再打一次时用） */
	UFUNCTION(BlueprintCallable, Category = "考核")
	void ResetRun();

	// ===== 成绩记录（存档要的就是这 8 个数字/文字）=====

	/**
	 * 大考结算完、档位查完之后调一次。
	 * 蓝图只要把这四个值传进来，存档系统会自动搬进 UMySaveGame，不用再逐个 Set。
	 */
	UFUNCTION(BlueprintCallable, Category = "考核|成绩")
	void RecordExamResult(int32 InKills, float InSeconds, FName InTierId, const FText& InAcademyName);

	/** 学府测验结算完、档位查完之后调一次（用法同上） */
	UFUNCTION(BlueprintCallable, Category = "考核|成绩")
	void RecordQuizResult(int32 InKills, float InSeconds, FName InTierId, const FText& InResourceText);

	/** 录到哪个学府（学府管家标题读这个；读档后也照样有值） */
	UFUNCTION(BlueprintPure, Category = "考核|成绩")
	FText GetAcademyName() const
	{
		return Records.AcademyName;
	}

	/** 成绩记录（蓝图想单独读某个字段时可以直接 Break 这个结构） */
	UPROPERTY(BlueprintReadOnly, Category = "考核|成绩")
	FMyArenaSaveState Records;

	/** 存档用：抓一份成绩快照 */
	UFUNCTION(BlueprintPure, Category = "考核|成绩")
	FMyArenaSaveState CaptureSaveState() const
	{
		return Records;
	}

	/** 读档用：把成绩写回来 */
	UFUNCTION(BlueprintCallable, Category = "考核|成绩")
	void RestoreSaveState(const FMyArenaSaveState& InState);

	/** 一场考核结束（清图 / 主动退出 / 玩家死亡都会播） */
	UPROPERTY(BlueprintAssignable, Category = "考核")
	FOnMyRunFinished OnRunFinished;

private:
	/** 当前这一场的结果 */
	UPROPERTY()
	FMyRunResult Result;

	/** 本场开始时的绝对时间（换关卡也照样准，不依赖定时器） */
	FDateTime StartTime;

	/** 有没有正在跑的一场 */
	bool bRunActive = false;
};
