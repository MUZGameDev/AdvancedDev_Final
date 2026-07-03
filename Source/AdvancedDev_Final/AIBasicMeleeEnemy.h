#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AIBasicMeleeEnemy.generated.h"

UCLASS()
class ADVANCEDDEV_FINAL_API AAIBasicMeleeEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	AAIBasicMeleeEnemy();

protected:
	virtual void BeginPlay() override;

	// UE5 Resmi Hasar Sistemi
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	// Montajlar
	UPROPERTY(EditAnywhere, Category = "AI|Animation")
	UAnimMontage* AttackMontage;

	UPROPERTY(EditAnywhere, Category = "AI|Animation")
	UAnimMontage* HitStunMontage;

	UPROPERTY(EditAnywhere, Category = "AI|Animation")
	UAnimMontage* DeathMontage;

	// Ayarlar
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Attributes")
	float Health = 80.0f;

	UPROPERTY(EditAnywhere, Category = "AI|Combat")
	float AttackRange = 120.0f;

	UPROPERTY(EditAnywhere, Category = "AI|Combat")
	float AttackDamage = 15.0f;

	UPROPERTY(EditAnywhere, Category = "AI|Combat")
	float AttackCooldown = 1.5f;

	bool bIsDead = false;
	bool bIsHitStunned = false;
	bool bCanAttack = true;

	AActor* TargetPlayer;

	// UE5 AI Controller Referansı
	class AAIController* EnemyAIController;

	FTimerHandle AttackCooldownTimerHandle;
	FTimerHandle HitStunTimerHandle;
	FTimerHandle ChaseTimerHandle; // Oyuncuyu sürekli takip etmek için timer

	// İç Fonksiyonlar
	void StartChasingPlayer();
	void ChasePlayerLoop(); // AI Move To çağıran döngü fonksiyonu
	void TriggerAttack();
	void ResetAttackCooldown();
	void ResetHitStun();

public:
	UFUNCTION(BlueprintCallable, Category = "AI|Combat")
	void MELEEAffectDamage();

	UFUNCTION(BlueprintCallable, Category = "AI|Combat")
	void TriggerDestroy();
};