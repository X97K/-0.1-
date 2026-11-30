// 考核（大考 / 学府测验）用到的数据类型：一场考核是什么类型、怎么结束、结果是多少。
//
// 为什么单独一个文件：
//   这套东西将来可能整段拔掉（比如只做学府不做考核的版本），
//   删掉 MyRunTypes.h + MyArenaSubsystem.h/.cpp 就行，不牵连别的系统。
#pragma once

#include "CoreMinimal.h"
#include "MyRunTypes.generated.h"

/** 这是一场什么考核。大考和测验的规则不同，但流程一样，所以共用一个子系统、靠这个字段区分 */
UENUM(BlueprintType)
enum class EMyRunMode : uint8
{
	None            UMETA(DisplayName = "无"),
	Exam            UMETA(DisplayName = "大考"),
	Quiz            UMETA(DisplayName = "学府测验")
};

/** 这场考核是怎么结束的。结算页的标题/配色按它分三种，不用再问任务系统 */
UENUM(BlueprintType)
enum class EMyRunFinishReason : uint8
{
	None            UMETA(DisplayName = "未结束"),
	Cleared         UMETA(DisplayName = "清图"),
	ManualExit      UMETA(DisplayName = "主动退出"),
	PlayerDeath     UMETA(DisplayName = "玩家死亡")
};

/**
 * 一场考核的结果。
 * 只记"数字"：击杀了多少、一共多少、用了多久、怎么结束的。
 * 档位（优异 / SSS …）和资源文案一律在蓝图里查表，所以这个结构体不用跟着改。
 */
USTRUCT(BlueprintType)
struct FMyRunResult
{
	GENERATED_BODY()

	/** 这一场是哪种考核 */
	UPROPERTY(BlueprintReadOnly, Category = "考核")
	EMyRunMode RunMode = EMyRunMode::None;

	/** 已击杀数量 */
	UPROPERTY(BlueprintReadOnly, Category = "考核")
	int32 KillCount = 0;

	/** 这一场一共要打几只（由 BeginRun 传入，用于顶部 "x / 21" 和"是否清图"） */
	UPROPERTY(BlueprintReadOnly, Category = "考核")
	int32 TotalCount = 0;

	/** 用时（秒）。结束时冻结，不再跟着真实时间走 */
	UPROPERTY(BlueprintReadOnly, Category = "考核")
	float ElapsedSeconds = 0.f;

	/** 是不是清图结束（等同 FinishReason == Cleared，留着给蓝图少写一次判断） */
	UPROPERTY(BlueprintReadOnly, Category = "考核")
	bool bCleared = false;

	/** 怎么结束的 */
	UPROPERTY(BlueprintReadOnly, Category = "考核")
	EMyRunFinishReason FinishReason = EMyRunFinishReason::None;
};

/**
 * 存档用：考核成绩的一份快照（8 个字段）。
 * 单独做成结构体，是为了让考核子系统自己打包/解包，
 * 存档系统只负责搬运，不用管这些字段将来怎么扩。
 */
USTRUCT(BlueprintType)
struct FMyArenaSaveState
{
	GENERATED_BODY()

	// ===== 大考 =====
	/** 大考击杀数 */
	UPROPERTY(BlueprintReadOnly, Category = "考核存档")
	int32 EntranceKills = 0;

	/** 大考用时（秒） */
	UPROPERTY(BlueprintReadOnly, Category = "考核存档")
	float EntranceSeconds = 0.f;

	/** 大考档位 ID：ExamExcellent / ExamGood / ExamFair / ExamPass / ExamFail */
	UPROPERTY(BlueprintReadOnly, Category = "考核存档")
	FName EntranceTier;

	/** 录取学府名（只做显示，学府之间不做逻辑判断，所以不存 ID） */
	UPROPERTY(BlueprintReadOnly, Category = "考核存档")
	FText AcademyName;

	// ===== 学府测验 =====
	/** 测验击杀数 */
	UPROPERTY(BlueprintReadOnly, Category = "考核存档")
	int32 QuizKills = 0;

	/** 测验用时（秒）；SSS 判定要用 */
	UPROPERTY(BlueprintReadOnly, Category = "考核存档")
	float QuizSeconds = 0.f;

	/** 测验档位 ID：SSS / SS / S / A / B */
	UPROPERTY(BlueprintReadOnly, Category = "考核存档")
	FName QuizTier;

	/** 测验拿到的资源文字（本轮只显示文字，不存实物） */
	UPROPERTY(BlueprintReadOnly, Category = "考核存档")
	FText QuizResourceText;
};
