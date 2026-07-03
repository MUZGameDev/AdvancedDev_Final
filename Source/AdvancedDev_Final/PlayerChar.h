#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "PlayerChar.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

// Animasyon sınıfının karakterin ölümünü dinleyebilmesi için bir Dynamic Delegate tanımlıyoruz
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCharacterDeathSignature);

UCLASS()
class ADVANCEDDEV_FINAL_API APlayerChar : public ACharacter
{
	GENERATED_BODY()

public:
	APlayerChar();

protected:
	virtual void BeginPlay() override;

	// !!! ÖNEMLİ: Zamanla mana düşürmek için artık Tick fonksiyonunu açıyoruz !!!
	virtual void Tick(float DeltaTime) override;

public:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:
	// Hareket ve Bakış Fonksiyonları
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	// Kamera Bileşenleri
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UCameraComponent* FollowCamera;

	// Enhanced Input Tanımlamaları
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* LookAction;

	// Yeni Girdiler (Sol tık ve Sağ tık için)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* SoftKickAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* HeavyKickAction;

	// Saldırı Fonksiyonları
	void OnSoftKickPressed();
	void OnHeavyKickPressed();

	// Can Değişkenleri
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes")
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes")
	float MaxHealth = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	bool bIsDead = false;

	// Karakterin şu an saldırı (tekme) animasyonunda olup olmadığını tutar
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsAttacking = false;

	// Yeni Giriş (SpellCast için tuş ataması)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* SpellCastAction;


	// Mana Değişkenleri
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes")
	float Mana = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes")
	float MaxMana = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float SpellManaCost = 25.0f;

	// Editörden hangi Projectile Blueprint'ini fırlatacağımızı seçmek için değişken
	UPROPERTY(EditAnywhere, Category = "Combat")
	TSubclassOf<class APlayerProjectile> ProjectileClass;

	// Ulti Giriş Aksiyonu
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* UltimateAction;

	void OnUltimatePressed();

	// Ulti Etki Alanı (Görünmez Küre)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	class USphereComponent* UltAreaCollision;

	// Küreye biri girdiğinde tetiklenecek fonksiyonlar
	UFUNCTION()
	void OnUltAreaBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// Ulti Değişkenleri
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsUltActive = false;

	float UltDuration = 5.0f;
	float UltManaDrainRate = 20.0f; // Saniyede azalacak mana (100 / 5 = 20)

	// Editörden ulti montajını seçebilmek için
	UPROPERTY(EditAnywhere, Category = "Animation")
	UAnimMontage* UltimateMontage;

	// Shift'e basınca çağrılacak ana fonksiyon
	void Dash();

	// Dash bittikten sonra tekrar basılabilmesini sağlayan fonksiyon
	void ResetDash();

	// Dash Ayarları
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Dash")
	float DashForce = 2000.0f; // Fırlatma hızı (Yetersiz gelirse artırabilirsin knk)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Dash")
	float DashCooldown = 1.0f; // Kaç saniyede bir dash atabilir?

	bool bCanDash = true;
	FTimerHandle DashCooldownTimerHandle;

	// Editörden IA_Dash'i bunun içine sürükleyip bağlayacağız
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	class UInputAction* DashAction;

public:
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	// Ölüm Olayı (AnimInstance buraya abone olacak)
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnCharacterDeathSignature OnCharacterDeath;

	// Dışarıdan animasyon sınıfının karakterin ne yaptığını okuyabilmesi için Getter fonksiyonları
	FORCEINLINE bool IsDead() const { return bIsDead; }

	// Animasyon bittiğinde bunu çağırıp durumu sıfırlayacağız
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ResetAttackState();

	// Animasyon içinden çağıracağımız, hasar kontrolünü başlatan ana fonksiyon
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void AttackHitCheck(float DamageAmount, float AttackRange, float AttackRadius);

	// Animasyon içindeki Notify tetiklediğinde projectile'ı spawn edecek fonksiyon
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SpawnProjectile();

	// Tuşa basıldığında çalışacak void fonksiyon (Input için)
	void OnSpellCastPressed();

	// void yerine bool yapıyoruz ve BlueprintCallable ekliyoruz
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool CanAndDoCastSpell();

	// Ultiyi dışarıdan kapatabilmek veya animasyonun bitişini tetiklemek için fonksiyon
	void DeactivateUltimate();

	// Dışarıdan (UI'dan) hazır materyal nesnesi alıp karaktere giydiren fonksiyon
	UFUNCTION(BlueprintCallable, Category = "Customization")
	void ChangeCharacterMaterial(UMaterialInterface* NewMaterial);
};