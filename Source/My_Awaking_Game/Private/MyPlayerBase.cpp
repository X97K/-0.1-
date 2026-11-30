#include "MyPlayerBase.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GE_InitAttributes_FromGameInstance.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "InputAction.h"
#include "MyAwakingGameInstance.h"
#include "MyArenaSubsystem.h"
#include "MyBossCharacter.h"
#include "MyGameplayAbility.h"
#include "MyGameplayTags.h"
#include "MyInventorySubsystem.h"
#include "MyMonsterCharacter.h"
#include "MyPlayerAbilitySystemComponent.h"
#include "MyProgressionSubsystem.h"
#include "PlayerAbilitySystemAttributeSet.h"
#include "TimerManager.h"

// Sets default values
AMyPlayerBase::AMyPlayerBase()
{
	PrimaryActorTick.bCanEverTick = true;

	AbilitySystemComponent = CreateDefaultSubobject<UMyPlayerAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	// Mixed 模式：单机也建议用，后面要联机时不用改
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// 属性容器挂在「ASC 拥有者」身上，ASC 会自动发现它，不需要手动 InitAbilityActorInfo
	AttributeSet = CreateDefaultSubobject<UPlayerAbilitySystemAttributeSet>(TEXT("AttributeSet"));

	// 属性初始化用的 GE：默认直接用 C++ 类，蓝图 Class Defaults 里想换也别换（换了记得 6 条 SetByCaller 标签要对上）
	InitAttributesEffectClass = UGE_InitAttributes_FromGameInstance::StaticClass();
}

UAbilitySystemComponent* AMyPlayerBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

// Called when the game starts or when spawned
void AMyPlayerBase::BeginPlay()
{
	Super::BeginPlay();

	// 先给自己贴一个"我是友方"的身份标签。
	// 用途：技能基类的索敌逻辑靠它区分敌我 —— 带 State.Team.Ally 的算自己人（Boss 默认不打），
	//      没带这个标签又持有 ASC 的一律当敌人（Boss 就是这一类）。
	// 用 AddLooseGameplayTag 而不是做成 GE：这是个"身份"，不占效果槽、不会被驱散，也不需要时长。
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTag(MyTags::State_Team_Ally.GetTag());
	}

	BindAttributeDelegates();
	GrantDefaultAbilities();
	// 天赋技能：觉醒流程已经把它写进 GameInstance，这里补授予（没觉醒过则为空，什么都不做）
	GrantTalentAbilityFromGameInstance();
	// 职业通用攻击：选职业流程写在 GameInstance 上，这里顶掉默认通用攻击（没选过则保留默认）
	GrantClassAbilityFromGameInstance();

	// 成长广播：子系统在就绑上，UI 只跟玩家打交道也能收到升级事件
	if (UMyProgressionSubsystem* Progression = GetProgressionSubsystem())
	{
		Progression->OnLevelChanged.AddDynamic(this, &AMyPlayerBase::HandleProgressionLevelChanged);
	}

	// 属性最后灌：先授技能再灌属性，灌的时候血条广播也接好了，UMG 能立刻刷一次
	InitAttributesFromGameInstance();

	// 读档的话，把位置和当前血蓝盖回去（必须在属性灌完之后，否则会被 GE 重置成满血）
	ApplyPendingRestore();

	// 每秒回蓝：不依赖任何外力，进游戏就开始回
	if (ManaRegenPerSecond > 0.f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(ManaRegenTimerHandle, this, &AMyPlayerBase::RegenerateMana, 1.0f, true);
		}
	}
}

// Called every frame
void AMyPlayerBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateRootState();
}

void AMyPlayerBase::RegenerateMana()
{
	if (!AbilitySystemComponent || ManaRegenPerSecond <= 0.f)
	{
		return;
	}

	const float MaxMana = AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetMaxManaAttribute());
	const float CurrentMana = AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetManaAttribute());
	if (MaxMana <= 0.f || CurrentMana >= MaxMana)
	{
		return; // 没蓝条 / 已经满了，不动
	}

	// 走 ASC 的属性修改：蓝条 UI 能收到变化事件；上限由 AttributeSet 的夹持逻辑负责
	AbilitySystemComponent->ApplyModToAttribute(UPlayerAbilitySystemAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, ManaRegenPerSecond);
}

void AMyPlayerBase::UpdateRootState()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	const bool bShouldRoot = AbilitySystemComponent->HasMatchingGameplayTag(MyTags::State_Debuff_Rooted.GetTag());
	if (bShouldRoot == bIsRooted)
	{
		return; // 状态没变，别每帧来回切移动模式
	}
	bIsRooted = bShouldRoot;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement)
	{
		return;
	}

	if (bIsRooted)
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
		UE_LOG(LogTemp, Log, TEXT("[状态] 玩家被禁锢：禁止移动"));
	}
	else
	{
		Movement->SetMovementMode(MOVE_Walking);
		UE_LOG(LogTemp, Log, TEXT("[状态] 玩家解除禁锢：恢复移动"));
	}
}

void AMyPlayerBase::BindAttributeDelegates()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// GetGameplayAttributeValueChangeDelegate 不是蓝图可调的（纯 C++ 接口），
	// 所以在这里接住它，再转成 OnAttributeChanged 给 UMG 用。
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UPlayerAbilitySystemAttributeSet::GetHealthAttribute()).AddUObject(this, &AMyPlayerBase::OnAttributeValueChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute()).AddUObject(this, &AMyPlayerBase::OnAttributeValueChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UPlayerAbilitySystemAttributeSet::GetManaAttribute()).AddUObject(this, &AMyPlayerBase::OnAttributeValueChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UPlayerAbilitySystemAttributeSet::GetMaxManaAttribute()).AddUObject(this, &AMyPlayerBase::OnAttributeValueChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UPlayerAbilitySystemAttributeSet::GetAttackAttribute()).AddUObject(this, &AMyPlayerBase::OnAttributeValueChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UPlayerAbilitySystemAttributeSet::GetDefenseAttribute()).AddUObject(this, &AMyPlayerBase::OnAttributeValueChanged);
}

void AMyPlayerBase::OnAttributeValueChanged(const FOnAttributeChangeData& Data)
{
	OnAttributeChanged.Broadcast(Data.Attribute, Data.OldValue, Data.NewValue);

	// 血量回到一半以上：解除「1 血危机」的锁定，下次再被打到 0 才会重新弹提示。
	// 放在这里而不是伤害回调里，是因为治疗 / 读档 / 重启关卡都会走属性变化。
	if (Data.Attribute == UPlayerAbilitySystemAttributeSet::GetHealthAttribute())
	{
		const float MaxHealth = GetMaxHealth();
		if (MaxHealth > 0.f && Data.NewValue > MaxHealth * 0.5f)
		{
			bFatalDamageNotified = false;
		}

		// 血量归 0 要分阶段处理。
		// 注意：有些扣血不是走 PreAttributeChange（比如气息那种周期 GE、或者上限变化导致的重算），
		// 所以这里必须再判断一次阶段 —— 否则体验阶段也会被当成"真正死亡"，人物被禁掉输入、原地不动。
		if (Data.NewValue <= 0.f && !bPlayerDead && !bRestoringHealth)
		{
			if (ShouldSurviveFatalDamage())
			{
				// 体验阶段：锁回 1 血 + 通知蓝图（和 PreAttributeChange 里的处理保持一致）
				if (AbilitySystemComponent)
				{
					bRestoringHealth = true;
					AbilitySystemComponent->SetNumericAttributeBase(
						UPlayerAbilitySystemAttributeSet::GetHealthAttribute(), 1.f);
					bRestoringHealth = false;
				}
				NotifyFatalDamage();
			}
			else
			{
				// 大考 / 学府阶段：真的死亡
				HandlePlayerDeath();
			}
		}
	}

	// 只有"血量变少"才算受击。
	// 属性初始化是把 0 灌成满血（数值变大），不会误触发。
	if (Data.Attribute == UPlayerAbilitySystemAttributeSet::GetHealthAttribute() && Data.NewValue < Data.OldValue)
	{
		// 掉得太少不播：死亡气息每秒只掉 0.1%，以前每次跳都播受击，人等于被无限硬直
		const float MaxHealth = GetMaxHealth();
		const float LostHealth = Data.OldValue - Data.NewValue;
		if (MaxHealth <= 0.f || LostHealth < MaxHealth * HitReactMinDamagePercent)
		{
			return;
		}

		PlayHitReact();
	}
}

void AMyPlayerBase::PlayHitReact()
{
	if (!HitReactMontage)
	{
		return; // 没配受击资产就跳过：不配也能正常玩
	}

	// 放技能时不播：受击蒙太奇会盖掉技能动作，导致技能永远放不完
	if (bSkipHitReactWhileCasting && AbilitySystemComponent
		&& AbilitySystemComponent->HasMatchingGameplayTag(MyTags::State_Ability_Activating.GetTag()))
	{
		return;
	}

	// 被连打时限频，免得每一下都从头重播
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastHitReactTime < HitReactCooldown)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}

	LastHitReactTime = Now;

	// 直接播蒙太奇：会盖掉当前动作，播完自动回 AnimBP 的状态机。
	// 蒙太奇里的 Slot 名必须是 DefaultSlot，否则静默不播。
	AnimInstance->Montage_Play(HitReactMontage, 1.0f);
	UE_LOG(LogTemp, Log, TEXT("[受击] 玩家播放受击动作：%s"), *HitReactMontage->GetName());
}

void AMyPlayerBase::GrantDefaultAbilities()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	if (BasicAttackAbilityClass)
	{
		AbilitySystemComponent->GiveAbilityWithInputTag(BasicAttackAbilityClass, MyTags::Input_Attack.GetTag());
	}
	if (SharedAttackAbilityClass)
	{
		AbilitySystemComponent->GiveAbilityWithInputTag(SharedAttackAbilityClass, MyTags::Input_Skill_Shared.GetTag());
	}
	if (UltimateAbilityClass)
	{
		// 不再无条件授予：境界/阶数到了才给（见 UltimateUnlockRealm / UltimateUnlockStage）
		TryGrantUltimate();
	}
}

bool AMyPlayerBase::IsUltimateUnlocked() const
{
	const UMyProgressionSubsystem* Progression = GetProgressionSubsystem();
	if (!Progression)
	{
		return false;
	}

	const FMyLevelInfo Info = Progression->GetLevelInfo();
	if (Info.RealmIndex != UltimateUnlockRealm)
	{
		return Info.RealmIndex > UltimateUnlockRealm;
	}
	return Info.StageIndex >= UltimateUnlockStage;
}

void AMyPlayerBase::TryGrantUltimate()
{
	if (!AbilitySystemComponent || !UltimateAbilityClass)
	{
		return;
	}

	// 已经授予过就不再重复：升级事件会反复触发，重复授予会叠出两个同槽技能
	if (AbilitySystemComponent->GetAbilityClassForInputTag(MyTags::Input_Skill_Ultimate.GetTag()))
	{
		return;
	}

	// 体验模式是教学关：无视等级直接给，让玩家先试大招手感。
	// 其它阶段（正式觉醒 / 任务 / 学府 / 考核）才看境界阶数。
	bool bUnlockByStage = false;
	if (const UMyAwakingGameInstance* GI = GetGameInstance<UMyAwakingGameInstance>())
	{
		bUnlockByStage = (GI->GetFlowStage() == EMyFlowStage::Experience);
	}

	if (!bUnlockByStage && !IsUltimateUnlocked())
	{
		return;
	}

	AbilitySystemComponent->GiveAbilityWithInputTag(UltimateAbilityClass, MyTags::Input_Skill_Ultimate.GetTag());

	if (bUnlockByStage)
	{
		UE_LOG(LogTemp, Log, TEXT("[大招] 已解锁：体验模式（无视等级）"));
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("[大招] 已解锁：境界 %d 阶 %d"), UltimateUnlockRealm, UltimateUnlockStage);
	}
}

void AMyPlayerBase::GrantTalentAbility(TSubclassOf<UMyGameplayAbility> TalentAbilityClass)
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// 先回收上一个天赋技能：否则重觉醒换天赋时，同一输入槽上会挂两个，
	// 按一次键同时触发两个技能，而且日志不会报错。
	AbilitySystemComponent->ClearAbilitiesByInputTag(MyTags::Input_Skill_Talent.GetTag());

	if (TalentAbilityClass)
	{
		AbilitySystemComponent->GiveAbilityWithInputTag(TalentAbilityClass, MyTags::Input_Skill_Talent.GetTag());
	}
}

void AMyPlayerBase::GrantTalentAbilityFromGameInstance()
{
	// 天赋技能类由觉醒流程写在 GameInstance 上（蓝图 Set 的，C++ 直接读成员）
	const UMyAwakingGameInstance* GameInstance = Cast<UMyAwakingGameInstance>(GetGameInstance());
	if (!GameInstance)
	{
		return;
	}

	GrantTalentAbility(GameInstance->SelectedTalentAbilityClass);
}

void AMyPlayerBase::GrantClassAbility(TSubclassOf<UMyGameplayAbility> ClassAbilityClass)
{
	// 传空 = "不覆盖"，保留默认通用攻击技能。
	// 注意这里和天赋技能不一样：天赋传空是要清掉的（重觉醒换天赋），
	//   但通用攻击槽本来就有默认技能，没选职业时不能把它清空。
	if (!AbilitySystemComponent || !ClassAbilityClass)
	{
		return;
	}

	// 先回收该槽上的旧技能（默认通用攻击 / 上一次选的职业攻击），再挂新的。
	// 不这么做的话，同一输入槽上会挂两个技能，按一次键同时触发两个。
	AbilitySystemComponent->ClearAbilitiesByInputTag(MyTags::Input_Skill_Shared.GetTag());
	AbilitySystemComponent->GiveAbilityWithInputTag(ClassAbilityClass, MyTags::Input_Skill_Shared.GetTag());
}

void AMyPlayerBase::GrantClassAbilityFromGameInstance()
{
	// 职业通用攻击技能类由选职业流程写在 GameInstance 上（蓝图 Set 的，C++ 直接读成员）
	const UMyAwakingGameInstance* GameInstance = Cast<UMyAwakingGameInstance>(GetGameInstance());
	if (!GameInstance)
	{
		return;
	}

	GrantClassAbility(GameInstance->SelectedClassAbilityClass);
}

void AMyPlayerBase::InitAttributesFromGameInstance()
{
	if (!AbilitySystemComponent || !InitAttributesEffectClass)
	{
		return;
	}

	// 读 GameInstance 里的最终属性 —— 走 C++ 基类直接读成员，不做按名字反射
	float FinalHP = 0.0f;
	float FinalMP = 0.0f;
	float FinalAttack = 0.0f;
	float FinalDefense = 0.0f;
	if (const UMyAwakingGameInstance* GameInstance = Cast<UMyAwakingGameInstance>(GetGameInstance()))
	{
		FinalHP = GameInstance->FinalHP;
		FinalMP = GameInstance->FinalMP;
		FinalAttack = GameInstance->FinalAttack;
		FinalDefense = GameInstance->FinalDefense;
	}

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(InitAttributesEffectClass, 1.0f, Context);
	if (!Spec.IsValid())
	{
		return;
	}

	// GE 里 6 条修饰符都是 SetByCaller，这里把「哪个属性拿哪个值」写清楚
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Health.GetTag(), FinalHP);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_MaxHealth.GetTag(), FinalHP);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Mana.GetTag(), FinalMP);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_MaxMana.GetTag(), FinalMP);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Attack.GetTag(), FinalAttack);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Defense.GetTag(), FinalDefense);

	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());

	// 灌完立刻回读一次：用来区分「属性真的没灌进去」和「UMG 没刷新」两类问题。
	// Output Log 里搜 [属性] 就能看到本次开局的真实数值。
	UE_LOG(LogTemp, Log, TEXT("[属性] 初始化完成：生命 %.0f/%.0f，蓝量 %.0f/%.0f，攻击 %.0f，防御 %.0f"),
		AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetHealthAttribute()),
		AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute()),
		AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetManaAttribute()),
		AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetMaxManaAttribute()),
		AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetAttackAttribute()),
		AbilitySystemComponent->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetDefenseAttribute()));
}

void AMyPlayerBase::ApplyPendingRestore()
{
	UMyAwakingGameInstance* GameInstance = Cast<UMyAwakingGameInstance>(GetGameInstance());
	if (!GameInstance || !GameInstance->bPendingRestore)
	{
		return;
	}

	// 1. 位置：只有存档里记了玩家坐标才瞬移（在菜单里存的档就没有坐标）
	if (GameInstance->bPendingTransform)
	{
		SetActorLocationAndRotation(
			GameInstance->PendingLocation,
			GameInstance->PendingRotation,
			false,
			nullptr,
			ETeleportType::TeleportPhysics);
	}

	// 2. 当前血蓝：上限 / 攻击 / 防御已经由 InitAttributesFromGameInstance 按 Final* 灌好了，
	//    这里只把"当前值"盖成存档时的数值（压血打完 Boss 存个档，读回来还是残血）
	if (AttributeSet)
	{
		AttributeSet->SetHealth(GameInstance->PendingHP);
		AttributeSet->SetMana(GameInstance->PendingMP);
	}

	// 用一次就清掉：不然以后正常切关卡还会被瞬移回去
	GameInstance->bPendingRestore = false;
	GameInstance->bPendingTransform = false;

	UE_LOG(LogTemp, Log, TEXT("[存档] 玩家已恢复：位置 (%.0f, %.0f, %.0f)，生命 %.0f，蓝量 %.0f"),
		GetActorLocation().X, GetActorLocation().Y, GetActorLocation().Z,
		AttributeSet ? AttributeSet->GetHealth() : 0.f,
		AttributeSet ? AttributeSet->GetMana() : 0.f);
}

// Called to bind functionality to input
void AMyPlayerBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	// 按键 -> 向 ASC 发"输入标签"，由标签找到对应技能再激活。
	// 蓝图里不再需要 Bind Action / 直接播动画。
	if (BasicAttackAction)
	{
		EnhancedInput->BindAction(BasicAttackAction, ETriggerEvent::Started, this, &AMyPlayerBase::Input_Attack);
	}
	if (SharedSkillAction)
	{
		EnhancedInput->BindAction(SharedSkillAction, ETriggerEvent::Started, this, &AMyPlayerBase::Input_SharedSkill);
	}
	if (TalentSkillAction)
	{
		EnhancedInput->BindAction(TalentSkillAction, ETriggerEvent::Started, this, &AMyPlayerBase::Input_TalentSkill);
	}
	if (UltimateAction)
	{
		EnhancedInput->BindAction(UltimateAction, ETriggerEvent::Started, this, &AMyPlayerBase::Input_Ultimate);
	}
}

void AMyPlayerBase::Input_Attack()
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByInputTag(MyTags::Input_Attack.GetTag());
	}
}

void AMyPlayerBase::Input_SharedSkill()
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByInputTag(MyTags::Input_Skill_Shared.GetTag());
	}
}

void AMyPlayerBase::Input_TalentSkill()
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByInputTag(MyTags::Input_Skill_Talent.GetTag());
	}
}

void AMyPlayerBase::Input_Ultimate()
{
	// 不直接放：先走一个「蓝图可接管」的入口。
	// 没覆写 = 和以前一样直接放；覆写了 = 可以先弹队友伤害确认窗口。
	RequestUltimate();
}

void AMyPlayerBase::RequestUltimate_Implementation()
{
	// 考核 / 学府阶段先不给用（这两个阶段的敌人强度还没调完，大招过于超标）。
	// 以后想开放，把这里的两行判断删掉即可。
	if (const UMyAwakingGameInstance* GI = GetGameInstance<UMyAwakingGameInstance>())
	{
		const EMyFlowStage Stage = GI->GetFlowStage();
		if (Stage == EMyFlowStage::Arena || Stage == EMyFlowStage::Academy)
		{
			UE_LOG(LogTemp, Log, TEXT("[大招] 当前阶段（考核/学府）禁用，忽略按键"));
			return;
		}
	}

	// C++ 兜底：弹窗没做 / 没覆写事件时，保持老行为（不弹窗、不带队友伤害）
	ActivateUltimate(false);
}

void AMyPlayerBase::ActivateUltimate(bool bIncludeAllies)
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// 标记只对「这一次」生效：大招结算时会被取走并清空
	bPendingUltimateIncludeAllies = bIncludeAllies;

	const bool bActivated = AbilitySystemComponent->TryActivateAbilityByInputTag(MyTags::Input_Skill_Ultimate.GetTag());

	// 没放出来（冷却中 / 正在放别的）就把标记清掉，
	// 否则会让「下一次」正常大招莫名其妙带上队友伤害
	if (!bActivated)
	{
		bPendingUltimateIncludeAllies = false;
	}
}

bool AMyPlayerBase::ConsumeUltimateIncludeAllies()
{
	const bool bResult = bPendingUltimateIncludeAllies;
	bPendingUltimateIncludeAllies = false;
	return bResult;
}

// ===== 玩家不死 / 提前结束 =====

void AMyPlayerBase::NotifyFatalDamage()
{
	// 一次「1 血危机」只通知一次：1 血时被连打，每一下都会走到这里，但只弹一次提示
	if (bFatalDamageNotified)
	{
		return;
	}
	bFatalDamageNotified = true;

	UE_LOG(LogTemp, Warning, TEXT("[流程] 玩家受到致命伤害（血量已锁在 1），下一帧通知蓝图"));

	// 不在属性结算途中创建 UMG（容易踩到重入），推到下一帧再发事件
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &AMyPlayerBase::BroadcastFatalDamage);
	}
	else
	{
		BroadcastFatalDamage();
	}
}

void AMyPlayerBase::BroadcastFatalDamage()
{
	OnPlayerFatalDamage();
}

bool AMyPlayerBase::ShouldSurviveFatalDamage() const
{
	// 体验阶段保持原来的"玩家不死"（锁 1 血），大考 / 学府打起来就允许真死。
	// 拿不到 GameInstance 时按"锁血"处理：宁可玩家不死，也别一出生就因为血量 0 判死。
	const UWorld* World = GetWorld();
	if (!World)
	{
		return true;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	if (!GameInstance)
	{
		return true;
	}

	// 第一道关：必须真的有「考核正在进行」。
	// 体验地图里根本没有考核，就算流程阶段被别的蓝图改乱，也绝不在这里倒下。
	const UMyArenaSubsystem* Arena = GameInstance->GetSubsystem<UMyArenaSubsystem>();
	if (!Arena || !Arena->IsRunActive())
	{
		return true;
	}

	// 第二道关：阶段得是大考 / 学府
	if (const UMyAwakingGameInstance* GI = Cast<UMyAwakingGameInstance>(GameInstance))
	{
		const EMyFlowStage Stage = GI->GetFlowStage();
		return Stage != EMyFlowStage::Arena && Stage != EMyFlowStage::Academy;
	}
	return true;
}

void AMyPlayerBase::HandlePlayerDeath()
{
	if (bPlayerDead)
	{
		return;
	}
	bPlayerDead = true;

	// 停输入 + 停移动：尸体不要再跑、也不要还能放技能
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	// 日志带上阶段和考核状态：万一以后再出现"体验关卡里莫名倒下"，一眼就能看出是哪个条件没拦住
	int32 StageInt = -1;
	bool bRunActive = false;
	if (const UWorld* World = GetWorld())
	{
		if (const UMyAwakingGameInstance* GI = Cast<UMyAwakingGameInstance>(World->GetGameInstance()))
		{
			StageInt = static_cast<int32>(GI->GetFlowStage());
		}
		if (const UMyArenaSubsystem* Arena = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UMyArenaSubsystem>() : nullptr)
		{
			bRunActive = Arena->IsRunActive();
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("[流程] 玩家真正死亡（血量归 0），通知蓝图 | 阶段=%d 考核进行中=%s"),
		StageInt, bRunActive ? TEXT("是") : TEXT("否"));

	// 只做表现和结算，蓝图里决定弹哪个界面
	OnPlayerDied();
}

float AMyPlayerBase::GetHealth() const
{
	return AttributeSet ? AttributeSet->GetHealth() : 0.0f;
}

float AMyPlayerBase::GetMaxHealth() const
{
	return AttributeSet ? AttributeSet->GetMaxHealth() : 0.0f;
}

float AMyPlayerBase::GetMana() const
{
	return AttributeSet ? AttributeSet->GetMana() : 0.0f;
}

float AMyPlayerBase::GetMaxMana() const
{
	return AttributeSet ? AttributeSet->GetMaxMana() : 0.0f;
}

float AMyPlayerBase::GetAttack() const
{
	return AttributeSet ? AttributeSet->GetAttack() : 0.0f;
}

float AMyPlayerBase::GetDefense() const
{
	return AttributeSet ? AttributeSet->GetDefense() : 0.0f;
}

float AMyPlayerBase::GetHealthPercent() const
{
	const float MaxHealth = GetMaxHealth();
	// 除零保护：属性还没灌（上限为 0）时返回 0，交给血条显示成空条，而不是 NaN
	return MaxHealth > 0.0f ? GetHealth() / MaxHealth : 0.0f;
}

float AMyPlayerBase::GetManaPercent() const
{
	const float MaxMana = GetMaxMana();
	return MaxMana > 0.0f ? GetMana() / MaxMana : 0.0f;
}

// ===== 技能栏 UI 用的查询：转发给 ASC，查询逻辑写在 ASC 里（那一层才拿得到技能规格）=====

TSubclassOf<UMyGameplayAbility> AMyPlayerBase::GetAbilityClassForInputTag(FGameplayTag InputTag) const
{
	return AbilitySystemComponent ? AbilitySystemComponent->GetAbilityClassForInputTag(InputTag) : nullptr;
}

float AMyPlayerBase::GetCooldownRemainingForInputTag(FGameplayTag InputTag) const
{
	return AbilitySystemComponent ? AbilitySystemComponent->GetCooldownRemainingForInputTag(InputTag) : 0.0f;
}

float AMyPlayerBase::GetCooldownPercentForInputTag(FGameplayTag InputTag) const
{
	return AbilitySystemComponent ? AbilitySystemComponent->GetCooldownPercentForInputTag(InputTag) : 0.0f;
}

// ===== 成长 / 背包转发：真正的数据在 GameInstance 子系统里，这里只做"门面" =====

UMyProgressionSubsystem* AMyPlayerBase::GetProgressionSubsystem() const
{
	UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UMyProgressionSubsystem>() : nullptr;
}

UMyInventorySubsystem* AMyPlayerBase::GetInventorySubsystem() const
{
	UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UMyInventorySubsystem>() : nullptr;
}

int32 AMyPlayerBase::AddExperience(int32 Amount)
{
	UMyProgressionSubsystem* Progression = GetProgressionSubsystem();
	return Progression ? Progression->AddExperience(Amount) : 0;
}

FMyLevelInfo AMyPlayerBase::GetLevelInfo() const
{
	UMyProgressionSubsystem* Progression = GetProgressionSubsystem();
	return Progression ? Progression->GetLevelInfo() : FMyLevelInfo();
}

TArray<FMyItemStack> AMyPlayerBase::GetInventorySnapshot() const
{
	UMyInventorySubsystem* Inventory = GetInventorySubsystem();
	return Inventory ? Inventory->GetSlots() : TArray<FMyItemStack>();
}

void AMyPlayerBase::HandleProgressionLevelChanged(const FMyLevelInfo& LevelInfo)
{
	// 升级时补一次大招授予：等级刚好在这时达标就能立刻出现在技能栏
	TryGrantUltimate();

	OnLevelChanged.Broadcast(LevelInfo);
}

void AMyPlayerBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UMyProgressionSubsystem* Progression = GetProgressionSubsystem())
	{
		Progression->OnLevelChanged.RemoveDynamic(this, &AMyPlayerBase::HandleProgressionLevelChanged);
	}

	Super::EndPlay(EndPlayReason);
}

// ============================================================================
// 调试
// ============================================================================

void AMyPlayerBase::KillAllEnemies()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FGameplayAttribute HealthAttribute = UPlayerAbilitySystemAttributeSet::GetHealthAttribute();
	int32 KilledCount = 0;

	// 杂兵：把血直接写 0，走它们自己的"血量归 0 → 死亡"流程，
	// 所以击杀计数（ReportKill）、掉落、动画都会照常发生。
	for (TActorIterator<AMyMonsterCharacter> It(World); It; ++It)
	{
		AMyMonsterCharacter* Monster = *It;
		if (!Monster || Monster->IsDead())
		{
			continue;
		}

		if (UAbilitySystemComponent* MonsterASC = Monster->GetAbilitySystemComponent())
		{
			MonsterASC->SetNumericAttributeBase(HealthAttribute, 0.f);
			++KilledCount;
		}
	}

	// Boss 同理：血写 0 会触发它自己的死亡逻辑
	for (TActorIterator<AMyBossCharacter> It(World); It; ++It)
	{
		AMyBossCharacter* Boss = *It;
		if (!Boss || Boss->IsDead())
		{
			continue;
		}

		if (UAbilitySystemComponent* BossASC = Boss->GetAbilitySystemComponent())
		{
			BossASC->SetNumericAttributeBase(HealthAttribute, 0.f);
			++KilledCount;
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("[调试] KillAllEnemies：一口气秒掉 %d 个敌人"), KilledCount);
}

void AMyPlayerBase::DebugAddGold(int32 Amount)
{
	UMyInventorySubsystem* Inventory =
		GetGameInstance() ? GetGameInstance()->GetSubsystem<UMyInventorySubsystem>() : nullptr;
	if (!Inventory)
	{
		return;
	}

	Inventory->AddGold(Amount);
	UE_LOG(LogTemp, Warning, TEXT("[调试] 龙币 %+d，当前 %d"), Amount, Inventory->GetGold());
}

void AMyPlayerBase::DebugAddPoints(int32 Amount)
{
	UMyProgressionSubsystem* Prog =
		GetGameInstance() ? GetGameInstance()->GetSubsystem<UMyProgressionSubsystem>() : nullptr;
	if (!Prog)
	{
		return;
	}

	Prog->AddAcademyPoints(Amount);
	UE_LOG(LogTemp, Warning, TEXT("[调试] 学院积分 %+d，当前 %d"), Amount, Prog->GetAcademyPoints());
}
