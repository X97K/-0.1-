// Boss 的「地面区域」：先亮一圈预警，过 N 秒后在范围内炸一下。
//
// 为什么做成独立 Actor 而不是塞在技能里：
//   技能只负责"往哪儿放、多大、伤害多少"，真正"亮多久、什么时候炸、炸到谁"全归这个 Actor。
//   以后想换成更漂亮的贴花 / 粒子 / 多层扩散，只改这一个类（或它的蓝图子类），技能不用动。
//
// 用法：技能里 SpawnActor 出来，紧接着调 InitZone(...)，剩下它自己跑完并销毁。
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"
#include "BossGroundZone.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UGameplayEffect;
class UAbilitySystemComponent;

UCLASS()
class MY_AWAKING_GAME_API ABossGroundZone : public AActor
{
	GENERATED_BODY()

public:
	ABossGroundZone();

	/**
	 * 初始化一块区域。
	 * @param InRadius        爆炸半径（厘米）
	 * @param InWarningTime   预警时间（秒）：这段时间里只显示不伤害
	 * @param InDamage        爆炸时对范围内目标造成的伤害（走 GE_Damage 的 FlatDamage）
	 * @param InSourceASC     谁放的（伤害结算要用它的 ASC 算来源）
	 * @param InAbilityLevel  技能等级（一般传 1）
	 */
	UFUNCTION(BlueprintCallable, Category = "Boss|GroundZone")
	void InitZone(float InRadius, float InWarningTime, float InDamage, UAbilitySystemComponent* InSourceASC, int32 InAbilityLevel);

	/** 根节点 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss|GroundZone")
	TObjectPtr<USceneComponent> SceneRoot;

	/** 预警的表现（默认用引擎自带圆柱当占位；在 BP 子类里换成一个半透明红色材质即可） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss|GroundZone")
	TObjectPtr<UStaticMeshComponent> ZoneMesh;

	/** 爆炸后这层表现再留多久（秒）才销毁 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|GroundZone", meta = (ClampMin = "0.0"))
	float LingerTime = 0.4f;

	/** 伤害 GE，默认 C++ 的 UGE_Damage */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|GroundZone")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

protected:
	virtual void BeginPlay() override;

private:
	/** 到点：按半径结算一次伤害，然后延时销毁 */
	void Explode();

	/** 预警结束时覆盖的半径 */
	float Radius = 300.f;

	/** 预警时长 */
	float WarningTime = 1.f;

	/** 爆炸伤害 */
	float Damage = 50.f;

	/** 技能等级 */
	int32 AbilityLevel = 1;

	/** 释放者的 ASC（弱引用，Boss 死了也不会留野指针） */
	TWeakObjectPtr<UAbilitySystemComponent> SourceASC;

	FTimerHandle ExplodeTimerHandle;
};
