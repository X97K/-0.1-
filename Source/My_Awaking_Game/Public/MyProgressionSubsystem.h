// 等级 / 经验 / 称号：跨关卡活着，所以放 GameInstance 子系统，不放在玩家身上。
//
// 为什么唯一入口是 AddExperience：
//   以后要加"双倍经验活动""经验加成 buff"，只改这一个函数内部，全项目自动生效。
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MyProgressionTypes.h"
#include "MyProgressionSubsystem.generated.h"

class UDataTable;

/** 升级：UI 绑这个刷新等级条 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMyProgressionLevelChanged, const FMyLevelInfo&, LevelInfo);

/** 每次加经验（含没升级）：用来弹飘字 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMyProgressionExpGained, int32, Amount, const FMyLevelInfo&, LevelInfo);

/** 解锁称号：用来弹提示 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMyProgressionTitleUnlocked, FName, TitleId);

/** 学院积分变化：学府管家等 UI 绑这个实时刷新 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMyAcademyPointsChanged, int32, NewPoints);

UCLASS()
class MY_AWAKING_GAME_API UMyProgressionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * 唯一加经验入口。
	 * Amount <= 0 直接返回，不打日志也不广播（击杀经验默认就是 0）。
	 * 返回值 = 实际加进去的经验（目前等于 Amount，留着以后有上限时用）。
	 */
	UFUNCTION(BlueprintCallable, Category = "成长")
	int32 AddExperience(int32 Amount);

	/** 拿一份等级快照给 UI */
	UFUNCTION(BlueprintPure, Category = "成长")
	FMyLevelInfo GetLevelInfo() const;

	/** 解锁称号（已解锁则忽略） */
	UFUNCTION(BlueprintCallable, Category = "成长")
	void UnlockTitle(FName TitleId);

	UFUNCTION(BlueprintPure, Category = "成长")
	bool HasTitle(FName TitleId) const;

	UFUNCTION(BlueprintPure, Category = "成长")
	TArray<FName> GetTitles() const;

	/** 是否已经到最高境界的半步（到顶后加经验只涨总经验，不再升阶） */
	UFUNCTION(BlueprintPure, Category = "成长")
	bool IsMaxLevel() const;

	/** 重开流程时清空（等级、总经验、称号全部回零） */
	UFUNCTION(BlueprintCallable, Category = "成长")
	void ResetProgression();

	/**
	 * 读档用：直接写回成长状态。
	 * 内部会按配表夹范围（境界/阶级不会越界），并广播一次 OnLevelChanged 让等级条刷新。
	 */
	UFUNCTION(BlueprintCallable, Category = "成长")
	void RestoreState(int32 InRealmIndex, int32 InStageIndex, int32 InCurrentExp, int32 InTotalExp, const TArray<FName>& InTitles);

	/**
	 * 战斗经验总开关：默认关。
	 * 正式关卡想开击杀经验时，把它和角色上的 ExpReward 一起打开即可，C++ 不用改。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "成长")
	bool bAllowCombatExp = false;

	/**
	 * 经验配表（DataTable，行结构 = FMyRealmDef）；留空就用内置兜底（100 起、每阶 +50）。
	 * 行是靠 RealmIndex 那一列找的，RowName 叫什么随意。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "成长")
	TObjectPtr<UDataTable> Config;

	UPROPERTY(BlueprintAssignable, Category = "成长")
	FOnMyProgressionLevelChanged OnLevelChanged;

	UPROPERTY(BlueprintAssignable, Category = "成长")
	FOnMyProgressionExpGained OnExpGained;

	UPROPERTY(BlueprintAssignable, Category = "成长")
	FOnMyProgressionTitleUnlocked OnTitleUnlocked;

	// ===== 学院积分 =====

	/** 当前学院积分 */
	UFUNCTION(BlueprintPure, Category = "成长|学院积分")
	int32 GetAcademyPoints() const
	{
		return AcademyPoints;
	}

	/** 加积分（测验奖励 / 任务奖励）；负数会被忽略 */
	UFUNCTION(BlueprintCallable, Category = "成长|学院积分")
	void AddAcademyPoints(int32 Delta);

	/** 读档用 */
	UFUNCTION(BlueprintCallable, Category = "成长|学院积分")
	void RestoreAcademyPoints(int32 InPoints);

	UPROPERTY(BlueprintAssignable, Category = "成长|学院积分")
	FOnMyAcademyPointsChanged OnAcademyPointsChanged;

private:
	/** 当前大境界（0 开始） */
	int32 RealmIndex = 0;

	/** 当前阶（1~11，11 = 半步） */
	int32 StageIndex = 1;

	/** 当前阶已累计的经验 */
	int32 CurrentExp = 0;

	/** 总经验 */
	int32 TotalExp = 0;

	/** 已解锁称号 */
	TSet<FName> Titles;

	/** 学院积分（学府管家显示） */
	int32 AcademyPoints = 0;

	/** 按 RealmIndex 找表里对应的那一行；没配表 / 找不到返回 nullptr（调用处走兜底） */
	const FMyRealmDef* FindRealmDef(int32 InRealmIndex) const;

	/** 当前境界这一阶升下一阶需要多少经验 */
	int32 GetRequiredExp() const;

	/** 当前境界有几阶 */
	int32 GetStageCount() const;

	/** 一共几个大境界 */
	int32 GetRealmCount() const;

	/** 1~10 阶 + 半步 */
	static FText MakeStageName(int32 InStageIndex);
};
