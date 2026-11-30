// 任务触发点：玩家走进盒子 → 接任务。
//
// 为什么做成独立 Actor：任务接取点会摆在任意场景里，
// 用蓝图摆位置最方便，而"接哪个任务、只触发一次"这种规则放 C++ 就统一了。
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyQuestTriggerActor.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class UMyQuestDefinition;

UCLASS()
class MY_AWAKING_GAME_API AMyQuestTriggerActor : public AActor
{
	GENERATED_BODY()

public:
	AMyQuestTriggerActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "任务触发")
	TObjectPtr<UBoxComponent> TriggerBox;

	/** 走进来要接哪个任务 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "任务触发")
	TObjectPtr<UMyQuestDefinition> QuestDefinition;

	/** 只触发一次（接完任务后再走回来不会重复触发） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "任务触发")
	bool bTriggerOnce = true;

	/** 触发成功：蓝图在这里做提示 / 音效 / 打开界面 */
	UFUNCTION(BlueprintImplementableEvent, Category = "任务触发")
	void OnTriggered(APawn* Picker);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	/** 已经触发过了（配合 bTriggerOnce） */
	bool bTriggered = false;
};
