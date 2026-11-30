// 拾取物基类：球体检测 → 进背包 → 通知任务 → 消失。
//
// 为什么基类放 C++：所有拾取物这段逻辑都一样，表现（模型/材质/音效/粒子）各不相同。
// 以后加草药、矿石、宝箱，只建蓝图子类 + 一个物品 DataAsset，C++ 不用动。
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyPickupActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;
class UMyItemDefinition;
class AMyPlayerBase;

UCLASS()
class MY_AWAKING_GAME_API AMyPickupActor : public AActor
{
	GENERATED_BODY()

public:
	AMyPickupActor();

	/** 检测范围（半径在蓝图里可以调大调小，不用改代码） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "拾取")
	TObjectPtr<USphereComponent> PickupSphere;

	/** 摆件模型：在蓝图子类里换 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "拾取")
	TObjectPtr<UStaticMeshComponent> PickupMesh;

	/** 捡到什么（填物品 DataAsset） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "拾取")
	TObjectPtr<UMyItemDefinition> ItemDefinition;

	/** 一次捡几个 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "拾取", meta = (ClampMin = "1"))
	int32 Count = 1;

	/**
	 * 是否必须"任务进行中"才能捡。
	 * 默认 false：随时都能捡；有任务在进行时才会计入任务进度。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "拾取")
	bool bRequireQuestActive = false;

	/** 捡到后是否消失 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "拾取")
	bool bDestroyOnPickup = true;

	/** 捡到了：蓝图在这里做特效 / 音效 */
	UFUNCTION(BlueprintImplementableEvent, Category = "拾取")
	void OnPickedUp(APawn* Picker);

	/** 纳戒满了捡不动：蓝图在这里提示「纳戒已满」（物品留在原地，不消失） */
	UFUNCTION(BlueprintImplementableEvent, Category = "拾取")
	void OnInventoryFull(APawn* Picker);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** 真正的拾取逻辑：Overlap 和距离兜底都走这里 */
	void TryPickup(AMyPlayerBase* Player);

	/** 距离兜底：球体碰撞没触发时，进入球体半径内也能捡 */
	void CheckProximityPickup();

	/** 距离检测的定时器 */
	FTimerHandle ProximityTimerHandle;

	/** 已经捡掉了，避免 Overlap 和距离检测重复触发 */
	bool bPickedUp = false;
};
