#include "PlayerAnimInstance.h"
#include "PlayerChar.h"
#include "GameFramework/CharacterMovementComponent.h"

void UPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	PlayerCharacter = Cast<APlayerChar>(TryGetPawnOwner());

	if (PlayerCharacter)
	{
		// Karakterin ölüm olayına (Delegate) kendi fonksiyonumuzu bağlıyoruz
		PlayerCharacter->OnCharacterDeath.AddDynamic(this, &UPlayerAnimInstance::HandleCharacterDeath);
	}
}

void UPlayerAnimInstance::NativeUpdateAnimation(float DeltaTime)
{
	Super::NativeUpdateAnimation(DeltaTime);

	if (PlayerCharacter == nullptr)
	{
		PlayerCharacter = Cast<APlayerChar>(TryGetPawnOwner());
		if (PlayerCharacter)
		{
			PlayerCharacter->OnCharacterDeath.AddDynamic(this, &UPlayerAnimInstance::HandleCharacterDeath);
		}
	}

	if (PlayerCharacter)
	{
		// Hız ve Havada olma durumları (Eski kodlar)
		FVector Velocity = PlayerCharacter->GetVelocity();
		Velocity.Z = 0.0f;
		GroundSpeed = Velocity.Size();

		if (PlayerCharacter->GetCharacterMovement())
		{
			bIsFalling = PlayerCharacter->GetCharacterMovement()->IsFalling();
		}

		// Her kare karakterden güncel ölüm durumunu kontrol et (Güvenlik amaçlı)
		bIsDead = PlayerCharacter->IsDead();
	}
}

void UPlayerAnimInstance::HandleCharacterDeath()
{
	bIsDead = true;
	// Karakter öldüğü an eğer bir vuruş animasyonu oynatılıyorsa onu zorla durdur
	StopAllMontages(0.2f);
}