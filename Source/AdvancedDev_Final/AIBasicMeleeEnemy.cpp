#include "AIBasicMeleeEnemy.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

// --- ESKİ AICONTROLLER.H YERİNE BU İKİ SATIRI EKLE ---
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h" // MoveTo isteklerinin detayları için şart
// -----------------------------------------------------

#include "Kismet/GameplayStatics.h"

AAIBasicMeleeEnemy::AAIBasicMeleeEnemy()
{
	// !!! ARTIK TICK FONKSİYONUNA İHTİYACIMIZ YOK, PERFORMANS İÇİN FALSE YAPIYORUZ !!!
	PrimaryActorTick.bCanEverTick = false;

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = 400.0f;

		// AI hareket ederken rotasyonunu otomatik olarak gittiği yöne çevirsin ayarı
		GetCharacterMovement()->bOrientRotationToMovement = true;
		bUseControllerRotationYaw = false; // Yapay zekanın titremesini engeller
	}

	// Karakter dünyaya yerleştirildiğinde veya spawn olduğunda otomatik olarak bir AI Controller atasın
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AAIBasicMeleeEnemy::BeginPlay()
{
	Super::BeginPlay();

	TargetPlayer = Cast<AActor>(GetWorld()->GetFirstPlayerController()->GetPawn());

	// Karakterin AI Controller'ını çekiyoruz
	EnemyAIController = Cast<AAIController>(GetController());

	if (TargetPlayer && EnemyAIController)
	{
		StartChasingPlayer();
	}
}

void AAIBasicMeleeEnemy::StartChasingPlayer()
{
	if (bIsDead || bIsHitStunned) return;

	// Her 0.3 saniyede bir oyuncunun yerini güncelleyip NavMesh üzerinde yol çizen timer'ı başlatıyoruz
	GetWorldTimerManager().SetTimer(ChaseTimerHandle, this, &AAIBasicMeleeEnemy::ChasePlayerLoop, 0.3f, true);
}

void AAIBasicMeleeEnemy::ChasePlayerLoop()
{
	if (bIsDead || bIsHitStunned || !TargetPlayer || !EnemyAIController) return;

	float DistanceToPlayer = FVector::Dist(GetActorLocation(), TargetPlayer->GetActorLocation());

	// Tolerans payı ekleyerek mesafeyi kontrol ediyoruz
	if (DistanceToPlayer <= (AttackRange + 50.0f))
	{
		// Menzildeysek navigasyonu tamamen kes ve saldırıya geç
		EnemyAIController->StopMovement();
		TriggerAttack();
	}
	else
	{
		// Oyuncu uzaksa kovalamaya devam et
		FAIMoveRequest MoveRequest;
		MoveRequest.SetGoalActor(TargetPlayer);

		// Durma yarıçapını Saldırı Menziline tam eşitliyoruz (Çakışma olmasın diye)
		MoveRequest.SetAcceptanceRadius(AttackRange);

		EnemyAIController->MoveTo(MoveRequest);
	}
}

void AAIBasicMeleeEnemy::TriggerAttack()
{
	// Eğer zaten affalladıysa, öldüyse veya saldırıyorsa (bCanAttack false ise) tekrar saldırma
	if (!bCanAttack || !AttackMontage || bIsHitStunned || bIsDead) return;

	bCanAttack = false;

	// --- KRİTİK DEĞİŞİKLİK: NAVİGASYONU TAMAMEN DURDURUYORUZ ---
	if (EnemyAIController)
	{
		EnemyAIController->StopMovement();
	}
	GetWorldTimerManager().ClearTimer(ChaseTimerHandle); // Saldırı boyunca oyuncuyu kovalamayı (MoveTo döngüsünü) dondur
	// --------------------------------------------------------

	if (GetMesh() && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Play(AttackMontage);
	}

	GetWorldTimerManager().SetTimer(AttackCooldownTimerHandle, this, &AAIBasicMeleeEnemy::ResetAttackCooldown, AttackCooldown, false);
}

void AAIBasicMeleeEnemy::ResetAttackCooldown()
{
	bCanAttack = true;

	// --- KRİTİK DEĞİŞİKLİK: SALDIRI BİTTİĞİNDE KOVALAMAYI YENİDEN BAŞLAT ---
	if (!bIsDead && !bIsHitStunned)
	{
		StartChasingPlayer();
	}
	// ---------------------------------------------------------------------
}

void AAIBasicMeleeEnemy::MELEEAffectDamage()
{
	if (bIsDead || !TargetPlayer) return;

	float DistanceToPlayer = FVector::Dist(GetActorLocation(), TargetPlayer->GetActorLocation());
	if (DistanceToPlayer <= AttackRange + 40.0f)
	{
		UGameplayStatics::ApplyDamage(TargetPlayer, AttackDamage, GetController(), this, UDamageType::StaticClass());
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Orange, TEXT("AI Sana Vurdu!"));
	}
}

float AAIBasicMeleeEnemy::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead) return 0.0f;

	Health -= DamageAmount;
	GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, FString::Printf(TEXT("Zombi Canı: %f"), Health));

	if (Health <= 0.0f)
	{
		bIsDead = true;
		GetWorldTimerManager().ClearTimer(AttackCooldownTimerHandle);
		GetWorldTimerManager().ClearTimer(HitStunTimerHandle);
		GetWorldTimerManager().ClearTimer(ChaseTimerHandle); // Takip timer'ını kapat

		if (EnemyAIController) EnemyAIController->StopMovement();
		if (GetCapsuleComponent()) GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		if (DeathMontage && GetMesh() && GetMesh()->GetAnimInstance())
		{
			GetMesh()->GetAnimInstance()->Montage_Play(DeathMontage);
		}
	}
	else
	{
		// AFFALLAMA (HIT STUN)
		bIsHitStunned = true;

		// Darbe yediği an NavMesh takibini durdur ve timer'ı duraklat
		if (EnemyAIController) EnemyAIController->StopMovement();
		GetWorldTimerManager().ClearTimer(ChaseTimerHandle);

		if (GetMesh() && GetMesh()->GetAnimInstance())
		{
			GetMesh()->GetAnimInstance()->Montage_Stop(0.1f, AttackMontage);

			if (HitStunMontage)
			{
				GetMesh()->GetAnimInstance()->Montage_Play(HitStunMontage);
				float StunDuration = HitStunMontage->GetPlayLength();
				GetWorldTimerManager().SetTimer(HitStunTimerHandle, this, &AAIBasicMeleeEnemy::ResetHitStun, StunDuration, false);
			}
			else
			{
				GetWorldTimerManager().SetTimer(HitStunTimerHandle, this, &AAIBasicMeleeEnemy::ResetHitStun, 0.5f, false);
			}
		}
	}

	return DamageAmount;
}

void AAIBasicMeleeEnemy::ResetHitStun()
{
	bIsHitStunned = false;
	// Affallama bittiğinde oyuncuyu kovalamayı yeniden başlatıyoruz
	StartChasingPlayer();
}

void AAIBasicMeleeEnemy::TriggerDestroy()
{
	Destroy();
}