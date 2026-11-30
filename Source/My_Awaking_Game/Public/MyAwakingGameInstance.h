// 全工程的 GameInstance C++ 基类。
// 为什么要有它：
//   觉醒 + 选职业流程算出来的「最终属性」，以及存读档要用的「待恢复数据」，都存在 GameInstance 里；
//   而 C++（AMyPlayerBase）要直接读这些值去初始化 GAS 属性。
//   把 BP_MyGameInstance 的父类重设成这个类，C++ 就能直接读成员变量，
//   不用「按名字反射硬读」那种改名就翻车的写法。
// 注意：E_AwakenState / ST_Class / ST_Talent 是蓝图里的枚举和结构体，C++ 声明不出同类型变量，
//       这三个继续留在 BP_MyGameInstance 里（C++ 侧目前不需要读它们）。
#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "MyFlowTypes.h"
#include "MyAwakingGameInstance.generated.h"

class UMyGameplayAbility;

/** 流程阶段变了：关卡 / UI 绑这个决定下一步弹什么 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMyFlowStageChanged, EMyFlowStage, OldStage, EMyFlowStage, NewStage);

UCLASS()
class MY_AWAKING_GAME_API UMyAwakingGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UMyAwakingGameInstance();

	// ===== 最终属性：觉醒 + 选职业算完存这里；玩家出生时由 AMyPlayerBase 灌进 AttributeSet =====
	// 默认值与玩家初始状态一致：100 血，蓝 / 攻 / 防为 0；实际数值由觉醒流程写入。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Awaken|FinalAttributes")
	float FinalHP = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Awaken|FinalAttributes")
	float FinalMP = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Awaken|FinalAttributes")
	float FinalAttack = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Awaken|FinalAttributes")
	float FinalDefense = 0.f;

	// ===== 天赋技能：觉醒抽到哪个天赋，就把对应的技能类存这里 =====
	// 为什么要存在 GameInstance：觉醒地图和战斗地图是两个关卡，GameInstance 是唯一活过切关卡的容器；
	//   而 ST_Talent / E_ElementType 是蓝图结构体和枚举，C++ 读不了，
	//   所以由蓝图在觉醒流程末尾 Set 这个「C++ 类型」的变量，玩家出生时 C++ 再读它去授予技能。
	// 留空 = 本次不授予天赋技能（还没走到觉醒流程时的兜底）。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Awaken|Talent")
	TSubclassOf<UMyGameplayAbility> SelectedTalentAbilityClass;

	// ===== 职业通用攻击技能：选了战士 / 元素师 / 御兽师，就把对应那套"通用攻击"的类存这里 =====
	// 三个职业共用同一个输入槽（Input.Skill.Shared），所以"按哪个键放哪套技能"由这个字段决定；
	//   和天赋技能一样，由蓝图在选职业流程末尾 Set，玩家出生时 C++ 再读它去授予。
	// 留空 = 不覆盖：仍然用 BP_PlayerBase 上配的默认通用攻击技能（没走到选职业流程时的兜底）。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Awaken|Class")
	TSubclassOf<UMyGameplayAbility> SelectedClassAbilityClass;

	/**
	 * 重觉醒专用：把觉醒流程写进 GameInstance 的运行时数据全部清回初始。
	 * 清的东西：最终属性、天赋 / 职业技能类、待恢复的读档数据，并把流程阶段重置为 Experience。
	 * 注意：蓝图的 AwakenState / SelectedTalent / SelectedClass 三个变量 C++ 读不到，
	 *       BP_MyGameInstance.ResetAwakenProgress 里调完这个函数后还要自己清那三个。
	 */
	UFUNCTION(BlueprintCallable, Category = "Awaken|Reset")
	void ResetAwakenData();

	// ===== 存读档：切关卡 / 读档后要恢复的数据先存这里，玩家 BeginPlay 时再搬回身上 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save|Pending")
	bool bPendingRestore = false;

	// ===== 流程阶段：只回答"现在走到哪一步"，弹哪个 UI 由关卡自己决定 =====
	/**
	 * 默认 Experience = 现状（直接进体验流程），所以加了这套东西也不会改变现有玩法。
	 * 注册流程真正启用时，把它改成 Register（代码或 BP_MyGameInstance 的 Class Defaults 都行）。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flow|Stage")
	EMyFlowStage FlowStage = EMyFlowStage::Experience;

	/** 注册名（注册流程写入；没注册时为空） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flow|Register")
	FString PlayerName;

	/** 阶段变化广播 */
	UPROPERTY(BlueprintAssignable, Category = "Flow|Stage")
	FOnMyFlowStageChanged OnFlowStageChanged;

	/** 切阶段（相同时不广播） */
	UFUNCTION(BlueprintCallable, Category = "Flow|Stage")
	void SetFlowStage(EMyFlowStage NewStage);

	UFUNCTION(BlueprintPure, Category = "Flow|Stage")
	EMyFlowStage GetFlowStage() const
	{
		return FlowStage;
	}

	// ===== 关卡流程 =====
	/**
	 * 「打完 Boss 之后去哪」的关卡名。
	 * 现在是空 = 不切关卡（只在日志里报一句），等你把「觉醒广场」那张图建好，
	 * 在这里（或在 BP_MyGameInstance 的 Class Defaults 里）填上图资产名就行，C++ 不用再改。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flow|Level")
	FName NextLevelName;

	/**
	 * 延迟若干秒后切到 NextLevelName 那一关。
	 * 用法：胜利 UI 弹出来后调一次，玩家有 N 秒看结算 / 看提示，到点自动进新关卡。
	 * 为什么放 GameInstance：它是唯一活过切关卡的容器，而且「下一关叫什么」属于流程数据。
	 * 重复调用会重新计时（后面那次覆盖前面那次），不会切两次。
	 */
	UFUNCTION(BlueprintCallable, Category = "Flow|Level")
	void TravelToNextLevelAfterDelay(float DelaySeconds = 10.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save|Pending")
	float PendingHP = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save|Pending")
	float PendingMP = 0.f;

	/** 读档时存档里的出生位置 / 朝向（bPendingTransform = true 时，玩家 BeginPlay 用它覆盖出生点） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save|Pending")
	FVector PendingLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save|Pending")
	FRotator PendingRotation = FRotator::ZeroRotator;

	/** 存档里有没有玩家位置：没有（比如在菜单里存的）就只恢复数据，不瞬移 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save|Pending")
	bool bPendingTransform = false;

private:
	/** 切关卡的倒计时句柄（只在这里用，蓝图看不到） */
	FTimerHandle TravelTimerHandle;

	/** 定时器到点后真正执行切关卡 */
	void TravelToNextLevel();
};
