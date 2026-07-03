#include "PlayerProjectile.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "PlayerChar.h"
#include "Kismet/GameplayStatics.h"

APlayerProjectile::APlayerProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	// Çarpışma küresini oluşturuyoruz
	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComp"));
	CollisionComp->InitSphereRadius(15.0f);
	CollisionComp->BodyInstance.SetCollisionProfileName("Projectile");

	// Çarpışma olayını fonksiyonumuza bağlıyoruz
	CollisionComp->OnComponentHit.AddDynamic(this, &APlayerProjectile::OnHit);

	CollisionComp->SetNotifyRigidBodyCollision(true); // "Simulation Generates Hit Events" ayarını açar
	CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	RootComponent = CollisionComp;

	// Mermi hareket bileşenini ekliyoruz ve hızlarını belirliyoruz
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMeshComp"));
	ProjectileMovement->UpdatedComponent = CollisionComp;
	ProjectileMovement->InitialSpeed = 2000.0f;
	ProjectileMovement->MaxSpeed = 2000.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 0.0f; // Havada düz gitsin, yerçekimi etkilemesin
}

void APlayerProjectile::BeginPlay()
{
	Super::BeginPlay();
}

void APlayerProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor && (OtherActor != this) && (OtherActor != GetOwner()))
	{
		// Sınıf ayrımı yapmadan direkt Unreal'ın genel hasar sistemini tetikliyoruz
		UGameplayStatics::ApplyDamage(
			OtherActor,          // Hasar alan aktör
			DamageAmount,        // Hasar miktarı
			GetInstigatorController(), // Hasarı veren kontrolcü
			this,                // Hasara sebep olan nesne
			UDamageType::StaticClass()
		);

		Destroy();
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, TEXT("Mermi Hasarı İletildi!"));
	}
}