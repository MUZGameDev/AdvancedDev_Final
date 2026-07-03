#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlayerProjectile.generated.h"

UCLASS()
class ADVANCEDDEV_FINAL_API APlayerProjectile : public AActor
{
	GENERATED_BODY()

public:
	APlayerProjectile();

protected:
	virtual void BeginPlay() override;

	// Merminin çarpışma (Fizik) küresi
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	class USphereComponent* CollisionComp;

	// Merminin uçmasını sağlayan Unreal bileşeni
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	class UProjectileMovementComponent* ProjectileMovement;

	// Çarpışma gerçekleştiğinde tetiklenecek fonksiyon
	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(EditAnywhere, Category = "Combat")
	float DamageAmount = 35.0f;
};