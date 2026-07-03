#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AITeleportMage.generated.h"

UCLASS()
class ADVANCEDDEV_FINAL_API AAITeleportMage : public ACharacter
{
	GENERATED_BODY()

public:
	AAITeleportMage();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI|Combat")
	class USphereComponent* ProximitySphere;

	UFUNCTION()
	void OnProximityOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// Işınlanma Mantığı
	void TeleportAway();
	void ResetTeleportCooldown(); // Cooldown'ı sıfırlayacak fonksiyon

	// Ateş Etme Mantığı (Artık Animasyon Tetikliyor)
	void StartShootingLoop();
	void TriggerAttackAnimation();

	// Montajlar (Editörden seçeceğiz)
	UPROPERTY(EditAnywhere, Category = "AI|Animation")
	UAnimMontage* AttackMontage;

	UPROPERTY(EditAnywhere, Category = "AI|Animation")
	UAnimMontage* DeathMontage;

	UPROPERTY(EditAnywhere, Category = "AI|Combat")
	TSubclassOf<class APlayerProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, Category = "AI|Combat")
	float TeleportDistance = 600.0f;

	// Cooldown Süresi (Saniye cinsinden, örn: 4 saniye)
	UPROPERTY(EditAnywhere, Category = "AI|Combat")
	float TeleportCooldownDuration = 4.0f;

	FTimerHandle ShootTimerHandle;
	FTimerHandle TeleportCooldownTimerHandle;

	AActor* TargetPlayer;
	bool bIsDead = false;
	bool bCanTeleport = true; // Cooldown kontrol kilidi

public:
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	// Animasyon Notify'ın tetikleyeceği mermi yaratma fonksiyonu
	UFUNCTION(BlueprintCallable, Category = "AI|Combat")
	void AISpawnProjectile();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Attributes")
	float Health = 100.0f;

	// Animasyon bittiğinde Blueprint'ten çağıracağımız fonksiyon
	UFUNCTION(BlueprintCallable, Category = "AI|Combat")
	void TriggerDestroy();
};