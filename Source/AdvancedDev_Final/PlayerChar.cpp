#include "PlayerChar.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Components/SphereComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h" // Trace fonksiyonları için en üste ekle!
#include "Engine/DamageEvents.h"
#include "Kismet/GameplayStatics.h" // En üste ekle!
#include "PlayerProjectile.h"

APlayerChar::APlayerChar()
{
	PrimaryActorTick.bCanEverTick = true;

	// 1. Kamera Kolunu (Spring Arm) Oluştur ve Karaktere Bağla
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f; // Karakterden uzaklık
	CameraBoom->bUsePawnControlRotation = true; // Kamerayı fareyle döndürebilmek için

	// 2. Kamerayı Oluştur ve Kamera Koluna Bağla
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false; // Kamera kola bağlı kalsın

	// Karakterin fareyle birlikte dönmesini engelle (Sadece kamera dönsün)
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Karakter hareket bileşenini al ve ayarlamaları yap
	if (GetCharacterMovement())
	{
		// Karakterin bastığın tuşun yönüne doğru otomatik dönmesini sağlar
		GetCharacterMovement()->bOrientRotationToMovement = true;

		// Dönüşün ne kadar hızlı/yumuşak olacağını belirler (Değer büyürse daha sert döner)
		GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	}

	// Ulti Alan Küresini Oluşturma ve Karaktere Bağlama
	UltAreaCollision = CreateDefaultSubobject<USphereComponent>(TEXT("UltAreaCollision"));
	UltAreaCollision->SetupAttachment(RootComponent);
	UltAreaCollision->SetSphereRadius(300.0f); // Karakterin etrafındaki 3 metrelik alan
	UltAreaCollision->SetCollisionProfileName(TEXT("Trigger")); // Sadece içinden geçme olayları için

	// Kürenin çarpışma olaylarını kapatıyoruz, sadece ulti açılınca aktif edeceğiz
	UltAreaCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APlayerChar::BeginPlay()
{
	Super::BeginPlay();

	// Enhanced Input Kontrolcüsünü (Subsystem) Aktif Et ve Mapping Context'i Bağla
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	// Küreye bir aktör girdiğinde tetiklenecek fonksiyonu bağlıyoruz
	if (UltAreaCollision)
	{
		UltAreaCollision->OnComponentBeginOverlap.AddDynamic(this, &APlayerChar::OnUltAreaBeginOverlap);
	}
}

void APlayerChar::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Input bileşenini Enhanced Input'a güvenli bir şekilde cast ediyoruz
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Fonksiyonları Input Action'lara bağlıyoruz (Bind)
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerChar::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerChar::Look);

		// Mevcut Move ve Look bindlarının altına bunları ekle:
		EnhancedInputComponent->BindAction(SoftKickAction, ETriggerEvent::Started, this, &APlayerChar::OnSoftKickPressed);
		EnhancedInputComponent->BindAction(HeavyKickAction, ETriggerEvent::Started, this, &APlayerChar::OnHeavyKickPressed);

		EnhancedInputComponent->BindAction(SpellCastAction, ETriggerEvent::Started, this, &APlayerChar::OnSpellCastPressed);

		EnhancedInputComponent->BindAction(UltimateAction, ETriggerEvent::Started, this, &APlayerChar::OnUltimatePressed);

		// --- YENİ ENHANCED INPUT DASH BAĞLANTISI ---
		if (DashAction)
		{
			// ETriggerEvent::Triggered -> Tuşa basıldığı an tetiklenmesini sağlar
			EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Triggered, this, &APlayerChar::Dash);
		}
	}
}

void APlayerChar::Move(const FInputActionValue& Value)
{
	// Eğer karakter ölüme gidiyorsa VEYA şu an saldırıyorsa hareketi engelle!
	if (bIsDead || bIsAttacking) return;

	// Klavyeden gelen X ve Y değerlerini alıyoruz (W/S -> Y, A/D -> X)
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// Kameranın baktığı açıyı baz alarak "İleri" ve "Sağ" yönlerini buluyoruz
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// İleri Yönü (Forward Vector)
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// Sağ Yönü (Right Vector)
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// Hareketi Karakter Hareket Bileşenine Ekliyoruz
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void APlayerChar::Look(const FInputActionValue& Value)
{
	// Fareden gelen X (Yatay) ve Y (Dikey) hareketini alıyoruz
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// Fare hareketine göre kamerayı döndürüyoruz
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void APlayerChar::OnSoftKickPressed()
{
	if (bIsDead || bIsAttacking || bIsUltActive) return;
	bIsAttacking = true;
	// Buraya gelecekte kombo veya vuruş collision mantığı eklenebilir.
}

void APlayerChar::OnHeavyKickPressed()
{
	if (bIsDead || bIsAttacking || bIsUltActive) return;
	bIsAttacking = true;
}

// Tekme animasyonu bittiğinde çağıracağımız fonksiyon
void APlayerChar::ResetAttackState()
{
	bIsAttacking = false;
}

// 1. Bu fonksiyon sadece tuşa basıldığında C++ içindeki mantığı çalıştıracak
void APlayerChar::OnSpellCastPressed()
{
	// Tuşa basıldığında harcayacak mana var mı diye alttaki fonksiyonu çağırıyoruz
	CanAndDoCastSpell();
}

bool APlayerChar::CanAndDoCastSpell()
{
	if (bIsDead || bIsAttacking || bIsUltActive) return false;

	if (Mana >= SpellManaCost)
	{
		Mana -= SpellManaCost; // Manayı düş
		bIsAttacking = true;   // Karakteri kilitle

		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Blue, FString::Printf(TEXT("Büyü Başarılı! Kalan Mana: %f"), Mana));
		return true; // Büyü yapılabilir, animasyonu oynatabilirsin sinyali
	}

	GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, TEXT("Yetersiz Mana!"));
	return false; // Mana yetersiz, animasyonu oynatma sinyali
}

float APlayerChar::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead) return 0.0f;

	Health = FMath::Clamp(Health - DamageAmount, 0.0f, MaxHealth);

	// Ölüm kısmının içine eklenecek (Örn: PlayerChar.cpp içindeki TakeDamage sonu)
	if (Health <= 0.0f)
	{
		bIsDead = true;
		if (GetCharacterMovement()) GetCharacterMovement()->DisableMovement();

		// UI için fare imlecini açıyoruz
		APlayerController* PC = Cast<APlayerController>(GetController());
		if (PC)
		{
			PC->SetShowMouseCursor(true);
			FInputModeUIOnly InputMode;
			PC->SetInputMode(InputMode);
		}

		// Blueprint tarafına "Karakter öldü, ölüm widget'ını ekrana basabilirsin" sinyalini gönderiyoruz
		OnCharacterDeath.Broadcast();
	}

	return DamageAmount;
}

void APlayerChar::AttackHitCheck(float DamageAmount, float AttackRange, float AttackRadius)
{
	if (bIsDead) return;

	// 1. Işının başlangıç noktasını karakterin göğüs/merkez noktası yapıyoruz
	FVector StartLocation = GetActorLocation();

	// 2. Bitiş noktasını, karakterin baktığı yöne doğru (Forward Vector) menzil kadar ileriye uzatıyoruz
	FVector EndLocation = StartLocation + (GetActorForwardVector() * AttackRange);

	// Işının çarpacağı nesne tiplerini (Pawn/Düşman) belirliyoruz
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECollisionChannel::ECC_Pawn));

	// Karakterin kendi kendine çarpmasını engellemek için kendisini yoksayıyoruz
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);

	FHitResult HitResult;

	// Görünmez bir küre fırlatıyoruz (Sphere Trace)
	bool bHit = UKismetSystemLibrary::SphereTraceSingleForObjects(
		GetWorld(),
		StartLocation,
		EndLocation,
		AttackRadius, // Kürenin genişliği (Örn: 20-30 cm)
		ObjectTypes,
		false,
		ActorsToIgnore,
		EDrawDebugTrace::ForDuration, // Editörde ışını kırmızı/yeşil çizgi olarak görmek için (Test amaçlı)
		HitResult,
		true
	);

	if (bHit && HitResult.GetActor())
	{
		AActor* HitActor = HitResult.GetActor();

		// Sadece "Düşman" aktörlere vurduğumuzda mana dolsun (Kendimize veya çevreye vurunca dolmasın)
		// Bunun için vurduğumuz şeyin bizim yazdığımız AI sınıfları olup olmadığını kontrol edebiliriz
		if (HitActor != this)
		{
			// Evrensel hasarımızı gönderiyoruz
			UGameplayStatics::ApplyDamage(
				HitActor,
				DamageAmount,
				GetController(),
				this,
				UDamageType::StaticClass()
			);

			// --- DÜZELTİLMİŞ KISIM ---
			// Başına 'float' yazarak yeniden tanımlamak yerine, 
			// direkt Header'dan gelen MaxMana değişkenini sınırlayıcı (Upper Bound) olarak kullanıyoruz.
			Mana = FMath::Clamp(Mana + 10.0f, 0.0f, MaxMana);

			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Blue, FString::Printf(TEXT("Tekme İsabet Etti! Mana: %f"), Mana));
			// -------------------------
		}
	}
}

void APlayerChar::SpawnProjectile()
{
	if (ProjectileClass == nullptr) return;

	// Karakterin önünde merminin doğacağı konumu hesaplıyoruz (Yaklaşık 1 metre önü)
	FVector SpawnLocation = GetActorLocation() + (GetActorForwardVector() * 150.0f) + (GetActorUpVector() * 50.0f);
	FRotator SpawnRotation = GetActorRotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = GetInstigator();

	// Nesneyi dünyada yaratıyoruz
	GetWorld()->SpawnActor<APlayerProjectile>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams);
}

void APlayerChar::OnUltimatePressed()
{
	if (bIsDead || bIsAttacking || bIsUltActive) return;

	// Şart: Mana tam olarak 100 olmalı!
	if (Mana >= 100.0f)
	{
		bIsUltActive = true;
		//bIsAttacking = true; // Diğer yetenekleri kilitlesin

		// Hareketi yavaşlatabilir veya tamamen durdurabiliriz. Tercihen durduralım:
		//if (GetCharacterMovement()) GetCharacterMovement()->DisableMovement();

		// Ulti Küresini Aktif Et (Düşmanları algılamaya başlasın)
		UltAreaCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

		// Blueprint tarafına paslamadan direkt C++'tan Loop Montajı Oynatıyoruz
		if (UltimateMontage && GetMesh() && GetMesh()->GetAnimInstance())
		{
			GetMesh()->GetAnimInstance()->Montage_Play(UltimateMontage);
		}
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, TEXT("Ulti Hazır Değil! Mana 100 Olmalı."));
	}
}

void APlayerChar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Eğer Ulti aktifse her kare çalışacak doğrusal mana azaltma mantığı
	if (bIsUltActive)
	{
		// Saniyede 20 mana olacak şekilde doğrusal azaltma
		Mana -= UltManaDrainRate * DeltaTime;
		Mana = FMath::Clamp(Mana, 0.0f, MaxMana);

		GEngine->AddOnScreenDebugMessage(-1, 0.01f, FColor::Cyan, FString::Printf(TEXT("ULTI AKTİF! Kalan Mana: %f"), Mana));

		// Mana 0'a ulaştığı an ultiyi kapat
		if (Mana <= 0.0f)
		{
			DeactivateUltimate();
		}
	}
}

void APlayerChar::OnUltAreaBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Ulti aktifken kürenin içine bir düşman girerse
	if (bIsUltActive && OtherActor && OtherActor != this)
	{
		// Düşmanın genel bir Actor olduğunu varsayarak direkt hasar gönderiyoruz (Cast yapmaya bile gerek kalmadı!)
		UGameplayStatics::ApplyDamage(
			OtherActor,                 // Hasar alacak düşman aktör
			9999.0f,                    // Devasa ulti hasarı
			GetController(),            // Hasarı veren oyuncu kontrolcüsü
			this,                       // Hasara sebep olan (Karakterin kendisi)
			UDamageType::StaticClass()
		);

		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, TEXT("ULTI HASARI İLETİLDİ!"));
	}
}

void APlayerChar::DeactivateUltimate()
{
	if (!bIsUltActive) return;

	bIsUltActive = false;
	//bIsAttacking = false; // Karakterin kilidini aç

	// Karakterin hareketini geri veriyoruz
	//if (GetCharacterMovement()) GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	// Kürenin algılamasını kapat
	UltAreaCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Oynatılan Loop Ulti Montajını durdur
	if (GetMesh() && GetMesh()->GetAnimInstance() && UltimateMontage)
	{
		GetMesh()->GetAnimInstance()->Montage_Stop(0.5f, UltimateMontage); // 0.5 saniyede yumuşakça dursun
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Orange, TEXT("Ulti Sona Erdi."));
}

void APlayerChar::ChangeCharacterMaterial(UMaterialInterface* NewMaterial)
{
	if (GetMesh() && NewMaterial)
	{
		// 0 numaralı materyal slotuna dışarıdan gelen hazır materyali komple atıyoruz
		GetMesh()->SetMaterial(0, NewMaterial);

		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, TEXT("Materyal Başarıyla Değiştirildi!"));
	}
}

void APlayerChar::Dash()
{
	// Eğer karakter ölüyse veya dash cooldown'daysa fırlama
	if (!bCanDash || bIsDead) return;

	bCanDash = false;

	// Karakter modelinin tam olarak baktığı İLERİ yön vektörünü alıyoruz
	FVector DashDirection = GetActorForwardVector();

	// Karakterin o anki mevcut hızını (Velocity) sıfırlıyoruz ki 
	// halihazırda koşuyorsa eski hızı dash kuvvetini baltalamasın, net bir fırlama olsun.
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}

	// Karakteri fırlatma vektörü: Yön * Kuvvet
	FVector LaunchVelocity = DashDirection * DashForce;

	// LaunchCharacter fonksiyonu karakteri anlık olarak uçurur.
	// bXYOverride = true: Karakterin X ve Y eksenindeki mevcut hızını tamamen ezer.
	// bZOverride = false: Karakter havadayken dash atarsa yerçekimi dikeyde tamamen sıfırlanmasın (istersen true yapabilirsin).
	LaunchCharacter(LaunchVelocity, true, false);

	// Dash sesini veya efektini tetiklemek istersen buraya yazabilirsin knk
	GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Purple, TEXT("DASH ATILDI!"));

	// Cooldown timer'ını başlatıyoruz
	GetWorldTimerManager().SetTimer(DashCooldownTimerHandle, this, &APlayerChar::ResetDash, DashCooldown, false);
}

void APlayerChar::ResetDash()
{
	bCanDash = true;
}