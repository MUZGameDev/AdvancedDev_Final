#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "PlayerAnimInstance.generated.h"

UCLASS()
class ADVANCEDDEV_FINAL_API UPlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaTime) override;

protected:
	// Ölüm olayını yakalayacak fonksiyon
	UFUNCTION()
	void HandleCharacterDeath();

	// Animasyon Blueprint'inin (AnimGraph) göreceği değişkenler
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	class APlayerChar* PlayerCharacter;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float GroundSpeed;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsFalling;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsDead;

	// C++ üzerinden tetikleyeceğimiz vuruş montajları (EditAnywhere ile editörden seçeceğiz)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Montages")
	UAnimMontage* SoftKickMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Montages")
	UAnimMontage* HeavyKickMontage;
};