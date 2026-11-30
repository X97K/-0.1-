// 游戏流程阶段：只回答"玩家现在走到哪一步"，不负责弹哪个 UI。
//
// 为什么单独一个文件：
//   以后这套流程如果要整段拔掉（比如这段只是未来项目里的一个副本），
//   删掉这个文件 + 撤销 GameInstance 里的 4 处引用就行，不会牵连别的系统。
#pragma once

#include "CoreMinimal.h"
#include "MyFlowTypes.generated.h"

/**
 * 流程阶段。
 * 默认值写在 UMyAwakingGameInstance 上，现在是 Experience（等于现状：直接进体验流程），
 * 等注册流程真正启用时，再改那个默认值。
 */
UENUM(BlueprintType)
enum class EMyFlowStage : uint8
{
	Register         UMETA(DisplayName = "注册"),
	Experience       UMETA(DisplayName = "体验模式"),
	FormalAwakening  UMETA(DisplayName = "正式觉醒"),
	QuestRunning     UMETA(DisplayName = "任务中"),
	Academy          UMETA(DisplayName = "学府"),

	// 注意：新值只能往后加，不要插在中间 —— 这是 uint8，插中间会把已存档的旧值全部错位。
	// Arena = 正在考核关里（大考 / 学府测验），死亡分流靠它走结算而不是"体验结束"。
	Arena            UMETA(DisplayName = "考核中")
};
