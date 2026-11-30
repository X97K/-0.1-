#include "PlayerAbilitySystemAttributeSet.h"

#include "MyPlayerBase.h"

UPlayerAbilitySystemAttributeSet::UPlayerAbilitySystemAttributeSet()
{
	// 攻击速度是"倍率"不是"数值"，默认必须是 1.0。
	// 为什么只在这里定默认值：玩家和 Boss 都走 GE_InitAttributes 灌血/攻/防，
	// 但没人会去灌 AttackSpeed，所以它的基准值只能由属性容器自己给。
	InitAttackSpeed(1.0f);
}

void UPlayerAbilitySystemAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	// 生命 / 蓝量：夹在 [0, 各自上限] 之间。
	// 为什么要有：伤害是"给生命加一个负数"，没有这道夹子血量会变成 -50 这种怪值，
	// 血条和"半血以下"判断全会跟着乱。
	// 注意：GE_InitAttributes 里是"先灌上限、再灌当前值"，所以这里读到的上限一定是对的。
	if (Attribute == GetHealthAttribute())
	{
		// 玩家和 Boss 共用这一个 AttributeSet，所以用 GetOuter() 区分：
		//   AttributeSet 是角色的子对象，GetOuter() 就是那个角色本身。
		AMyPlayerBase* Player = Cast<AMyPlayerBase>(GetOuter());
		if (Player)
		{
			// 「致命伤害」的判定点：
			//   进到这个函数时 NewValue 还是「没夹过的原始结果」，所以能看出这一下本来会打到 0 或以下。
			//   小口掉血（比如气息每秒 0.1%）不会掉到 0，所以不会误报。
			//   另外要确认属性已经灌过了（上限 > 0、当前 > 0），
			//   否则开局还没初始化时可能被误判成"致命伤害"，一出生就弹结束提示。
			if (NewValue <= 0.0f && GetMaxHealth() > 0.0f && GetHealth() > 0.0f)
			{
				// 体验阶段：保持"玩家不死"，锁在 1 血 + 通知蓝图弹提前结束提示
				if (Player->ShouldSurviveFatalDamage())
				{
					Player->NotifyFatalDamage();
					NewValue = FMath::Clamp(NewValue, 1.0f, GetMaxHealth());
				}
				// 大考 / 学府阶段：不锁血，让它归 0。
				// 归 0 后血量变化回调里会触发 OnPlayerDied（真正死亡）。
				else
				{
					NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
				}
			}
			else
			{
				// 没打到 0：正常夹在 [0, 上限]
				NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
			}
		}
		else
		{
			// Boss 不受影响，照旧能被打到 0（0 才算死）
			NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
		}
	}
	else if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
	}
	else if (Attribute == GetMaxHealthAttribute() || Attribute == GetMaxManaAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.0f);
	}
}
