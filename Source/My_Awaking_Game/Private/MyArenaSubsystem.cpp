#include "MyArenaSubsystem.h"

#include "Engine/Engine.h"

bool UMyArenaSubsystem::BeginRun(EMyRunMode InRunMode, int32 InTotalCount)
{
	if (InRunMode == EMyRunMode::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("[考核] BeginRun 失败：RunMode 是空值"));
		return false;
	}

	if (bRunActive)
	{
		// 上一场还没结算就又想开一场：拒绝，避免"进图两次数字串了"
		UE_LOG(LogTemp, Warning, TEXT("[考核] BeginRun 失败：已经有一场在跑（击杀 %d / %d）"),
			Result.KillCount, Result.TotalCount);
		return false;
	}

	Result = FMyRunResult();
	Result.RunMode = InRunMode;
	Result.TotalCount = FMath::Max(0, InTotalCount);

	// 用绝对时间，不用 FTimerHandle：换关卡定时器会没，时间戳不会
	StartTime = FDateTime::Now();
	bRunActive = true;

	UE_LOG(LogTemp, Log, TEXT("[考核] 开始：%s，共 %d 只"),
		InRunMode == EMyRunMode::Exam ? TEXT("大考") : TEXT("学府测验"),
		Result.TotalCount);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Cyan,
			FString::Printf(TEXT("[考核] 开始（%d 只）"), Result.TotalCount));
	}

	return true;
}

int32 UMyArenaSubsystem::ReportKill(int32 Delta)
{
	// 没在考核中：不计（平时打怪 / 别的关卡照常刷怪也不会污染成绩）
	if (!bRunActive || Delta <= 0)
	{
		return Result.KillCount;
	}

	Result.KillCount += Delta;

	// 用 Log 级别：方便在 Exam_Map 里直接看输出日志确认"现在杀了几只"
	UE_LOG(LogTemp, Log, TEXT("[考核] 击杀 +%d -> %d / %d"),
		Delta, Result.KillCount, Result.TotalCount);

	// 杀满了就自动结算：不用等蓝图按 Z，也不怕蓝图忘了调 FinishRun。
	// TotalCount <= 0 表示"没设目标数"，不自动结算（避免一杀就结束）。
	if (Result.TotalCount > 0 && Result.KillCount >= Result.TotalCount)
	{
		FinishRun(EMyRunFinishReason::Cleared);
	}

	return Result.KillCount;
}

bool UMyArenaSubsystem::FinishRun(EMyRunFinishReason Reason)
{
	if (!bRunActive)
	{
		// 三条收尾线（清图 / Z 键 / 死亡）各调一次很正常，多调的直接忽略
		UE_LOG(LogTemp, Verbose, TEXT("[考核] FinishRun 忽略：当前没有进行中的考核"));
		return false;
	}

	// 先把用时冻结，再关掉"进行中"，广播出去的就是最终数据
	Result.ElapsedSeconds = GetElapsedSeconds();
	Result.FinishReason = Reason;
	Result.bCleared = (Reason == EMyRunFinishReason::Cleared);
	bRunActive = false;

	UE_LOG(LogTemp, Log, TEXT("[考核] 结束：%s，击杀 %d / %d，用时 %.1f 秒"),
		Reason == EMyRunFinishReason::Cleared ? TEXT("清图")
			: Reason == EMyRunFinishReason::ManualExit ? TEXT("主动退出") : TEXT("玩家死亡"),
		Result.KillCount, Result.TotalCount, Result.ElapsedSeconds);

	OnRunFinished.Broadcast(Result);

	return true;
}

float UMyArenaSubsystem::GetElapsedSeconds() const
{
	// 已结束：返回冻结的最终用时；进行中：实时算
	if (!bRunActive)
	{
		return Result.ElapsedSeconds;
	}

	return FMath::Max(0.f, static_cast<float>((FDateTime::Now() - StartTime).GetTotalSeconds()));
}

void UMyArenaSubsystem::ResetRun()
{
	// 只清"当前这一场"，Records（成绩）不动 —— 成绩要留着存档
	bRunActive = false;
	Result = FMyRunResult();

	UE_LOG(LogTemp, Log, TEXT("[考核] 当前这一场已清空（成绩记录保留）"));
}

void UMyArenaSubsystem::RecordExamResult(int32 InKills, float InSeconds, FName InTierId, const FText& InAcademyName)
{
	Records.EntranceKills = FMath::Max(0, InKills);
	Records.EntranceSeconds = FMath::Max(0.f, InSeconds);
	Records.EntranceTier = InTierId;
	Records.AcademyName = InAcademyName;

	UE_LOG(LogTemp, Log, TEXT("[考核] 记大考成绩：%d 杀 / %.1f 秒 / 档位 %s / 学府 %s"),
		Records.EntranceKills,
		Records.EntranceSeconds,
		*Records.EntranceTier.ToString(),
		*Records.AcademyName.ToString());
}

void UMyArenaSubsystem::RecordQuizResult(int32 InKills, float InSeconds, FName InTierId, const FText& InResourceText)
{
	Records.QuizKills = FMath::Max(0, InKills);
	Records.QuizSeconds = FMath::Max(0.f, InSeconds);
	Records.QuizTier = InTierId;
	Records.QuizResourceText = InResourceText;

	UE_LOG(LogTemp, Log, TEXT("[考核] 记测验成绩：%d 杀 / %.1f 秒 / 档位 %s"),
		Records.QuizKills,
		Records.QuizSeconds,
		*Records.QuizTier.ToString());
}

void UMyArenaSubsystem::RestoreSaveState(const FMyArenaSaveState& InState)
{
	Records = InState;

	UE_LOG(LogTemp, Log, TEXT("[考核] 读档成绩：大考 %d 杀 / 档位 %s / 学府 %s；测验 %d 杀 / 档位 %s"),
		Records.EntranceKills,
		*Records.EntranceTier.ToString(),
		*Records.AcademyName.ToString(),
		Records.QuizKills,
		*Records.QuizTier.ToString());
}
