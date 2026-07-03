#include "AITeleportMage.h"
#include "Components/SphereComponent.h"
#include "PlayerChar.h"
#include "PlayerProjectile.h"
#include "Kismet/KismetMathLibrary.h"

AAITeleportMage::AAITeleportMage()
{
	PrimaryActorTick.bCanEverTick = true;

	ProximitySphere = CreateDefaultSubobject<USphereComponent>(TEXT("ProximitySphere"));
	ProximitySphere->SetupAttachment(RootComponent);
	ProximitySphere->SetSphereRadius(250.0f);

	// --- HATALI SATIRI SİLİP BU BLOKLA DEĞİŞTİRİN ---
	// Kürenin fiziksel nesneleri (veya editörün placement sistemini) engellemesini tamamen kapatıyoruz
	ProximitySphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ProximitySphere->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);

	// Tüm kanalları görmezden gel (Ignore) yapıyoruz, böylece nesne yerleştirirken yok sayılır
	ProximitySphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	// Sadece oyuncuyu (Pawn) algılayabilmesi için Overlap izni veriyoruz
	ProximitySphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	// ------------------------------------------------

	bCanTeleport = true; // Başlangıçta ışınlanabilir
}

void AAITeleportMage::BeginPlay()
{
	Super::BeginPlay();

	if (ProximitySphere)
	{
		ProximitySphere->OnComponentBeginOverlap.AddDynamic(this, &AAITeleportMage::OnProximityOverlap);
	}

	TargetPlayer = Cast<AActor>(GetWorld()->GetFirstPlayerController()->GetPawn());

	if (TargetPlayer)
	{
		StartShootingLoop();
	}
}

void AAITeleportMage::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsDead && TargetPlayer)
	{
		FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), TargetPlayer->GetActorLocation());
		LookAtRotation.Pitch = 0.0f;
		LookAtRotation.Roll = 0.0f;
		SetActorRotation(LookAtRotation);
	}
}

void AAITeleportMage::OnProximityOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bIsDead) return;

	// Eğer yaklaşan oyuncuysa VE Cooldown aktif değilse (bCanTeleport true ise)
	if (OtherActor && OtherActor == TargetPlayer && bCanTeleport)
	{
		TeleportAway();
	}
}

void AAITeleportMage::TeleportAway()
{
	bCanTeleport = false; // Kilidi kapat (Artık ışınlanamaz)

	// Işınlanma işlemini yap
	FVector BackwardDirection = -GetActorForwardVector();
	FVector NewLocation = GetActorLocation() + (BackwardDirection * TeleportDistance);
	SetActorLocation(NewLocation, true);

	GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, TEXT("AI: Işınlandım! Cooldown başladı."));

	// Belirlediğimiz süre kadar sonra kilidi açacak timer'ı başlatıyoruz
	GetWorldTimerManager().SetTimer(TeleportCooldownTimerHandle, this, &AAITeleportMage::ResetTeleportCooldown, TeleportCooldownDuration, false);
}

void AAITeleportMage::ResetTeleportCooldown()
{
	bCanTeleport = true; // Süre bitti, kilit açıldı!
	GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Purple, TEXT("AI: Işınlanma tekrar hazır!"));
}

void AAITeleportMage::StartShootingLoop()
{
	// Direkt mermi basmak yerine animasyonu tetikleyen fonksiyonu çağırıyoruz
	GetWorldTimerManager().SetTimer(ShootTimerHandle, this, &AAITeleportMage::TriggerAttackAnimation, 4.0f, true);
}

void AAITeleportMage::TriggerAttackAnimation()
{
	if (bIsDead || !AttackMontage) return;

	// Saldırı animasyon montajını oynat
	if (GetMesh() && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Play(AttackMontage);
	}
}

// Bu fonksiyonu artık merminin çıkmasını istediğimiz karedeki Anim Notify tetikleyecek!
void AAITeleportMage::AISpawnProjectile()
{
	if (bIsDead || !ProjectileClass || !TargetPlayer) return;

	FVector SpawnLocation = GetActorLocation() + (GetActorForwardVector() * 80.0f) + (GetActorUpVector() * 30.0f);
	FRotator SpawnRotation = GetActorRotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	GetWorld()->SpawnActor<APlayerProjectile>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
}

float AAITeleportMage::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead) return 0.0f;

	Health -= DamageAmount;
	GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, FString::Printf(TEXT("AI Canı Düştü: %f"), Health));

	if (Health <= 0.0f)
	{
		bIsDead = true;
		GetWorldTimerManager().ClearTimer(ShootTimerHandle);
		GetWorldTimerManager().ClearTimer(TeleportCooldownTimerHandle);

		if (ProximitySphere) ProximitySphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		if (DeathMontage && GetMesh() && GetMesh()->GetAnimInstance())
		{
			GetMesh()->GetAnimInstance()->Montage_Play(DeathMontage);
		}
	}

	return DamageAmount;
}

void AAITeleportMage::TriggerDestroy()
{
	Destroy();
}