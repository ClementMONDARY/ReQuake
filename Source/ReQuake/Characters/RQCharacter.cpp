#include "Characters/RQCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/RQHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"
#include "ReQuake.h"
#include "Weapons/RQWeapon.h"

ARQCharacter::ARQCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 90.f);
	BaseEyeHeight = 70.f;

	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, BaseEyeHeight));
	FirstPersonCamera->bUsePawnControlRotation = true;

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -90.f), FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->bCastHiddenShadow = true;

	AnimSourceMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("AnimSourceMesh"));
	AnimSourceMesh->SetupAttachment(GetMesh());
	AnimSourceMesh->SetHiddenInGame(true);
	AnimSourceMesh->SetCastShadow(false);
	AnimSourceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AnimSourceMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	HealthComponent = CreateDefaultSubobject<URQHealthComponent>(TEXT("HealthComponent"));

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->MaxWalkSpeed = 800.f;
	Movement->MaxAcceleration = 6000.f;
	Movement->BrakingDecelerationWalking = 4000.f;
	Movement->GroundFriction = 8.f;
	Movement->JumpZVelocity = 600.f;
	Movement->GravityScale = 1.5f;
	Movement->AirControl = 0.6f;
	Movement->BrakingDecelerationFalling = 0.f;
	Movement->FallingLateralFriction = 0.f;
}

// ---------------------------------------------------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------------------------------------------------

void ARQCharacter::BeginPlay()
{
	Super::BeginPlay();

	HealthComponent->OnDeath.AddUniqueDynamic(this, &ARQCharacter::HandleDeath);

	if (HasAuthority())
	{
		for (const TSubclassOf<ARQWeapon>& WeaponClass : DefaultWeaponClasses)
		{
			AddWeapon(WeaponClass);
		}
	}
}

void ARQCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (ARQWeapon* Weapon : Weapons)
	{
		if (IsValid(Weapon))
		{
			Weapon->Destroy();
		}
	}
	Weapons.Reset();

	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------------------------------------------------

void ARQCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogReQuake, Error, TEXT("%s requires an EnhancedInputComponent (check DefaultInputComponentClass)."), *GetName());
		return;
	}

	if (!MoveAction || !LookAction || !JumpAction || !FireAction || !NextWeaponAction)
	{
		UE_LOG(LogReQuake, Warning, TEXT("%s: one or more input actions are not assigned in the Blueprint."), *GetName());
	}

	if (MoveAction)
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ARQCharacter::Move);
	}

	if (LookAction)
	{
		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ARQCharacter::Look);
	}

	if (JumpAction)
	{
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}

	if (FireAction)
	{
		EnhancedInput->BindAction(FireAction, ETriggerEvent::Triggered, this, &ARQCharacter::Fire);
	}

	if (NextWeaponAction)
	{
		EnhancedInput->BindAction(NextWeaponAction, ETriggerEvent::Started, this, &ARQCharacter::NextWeapon);
	}
}

void ARQCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Input.Y);
	AddMovementInput(GetActorRightVector(), Input.X);
}

void ARQCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	AddControllerYawInput(Input.X);
	AddControllerPitchInput(Input.Y);
}

bool ARQCharacter::CanAct() const
{
	return IsAlive() && !(Controller && Controller->IsMoveInputIgnored());
}

bool ARQCharacter::CanJumpInternal_Implementation() const
{
	return Super::CanJumpInternal_Implementation() && CanAct();
}

// ---------------------------------------------------------------------------------------------------------------------
// Weapons
// ---------------------------------------------------------------------------------------------------------------------

bool ARQCharacter::AddWeapon(TSubclassOf<ARQWeapon> WeaponClass)
{
	if (!WeaponClass || !HasAuthority())
	{
		return false;
	}

	for (const ARQWeapon* OwnedWeapon : Weapons)
	{
		if (OwnedWeapon && OwnedWeapon->GetClass() == WeaponClass)
		{
			return false;
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;

	ARQWeapon* NewWeapon = GetWorld()->SpawnActor<ARQWeapon>(WeaponClass, FTransform::Identity, SpawnParams);
	if (!NewWeapon)
	{
		return false;
	}

	NewWeapon->AttachToComponent(FirstPersonCamera, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	NewWeapon->SetActorRelativeTransform(NewWeapon->GetViewTransform());
	NewWeapon->SetEquipped(false);

	const int32 NewIndex = Weapons.Add(NewWeapon);
	if (CurrentWeaponIndex == INDEX_NONE)
	{
		EquipWeapon(NewIndex);
	}
	return true;
}

ARQWeapon* ARQCharacter::GetCurrentWeapon() const
{
	return Weapons.IsValidIndex(CurrentWeaponIndex) ? Weapons[CurrentWeaponIndex].Get() : nullptr;
}

void ARQCharacter::EquipWeapon(int32 WeaponIndex)
{
	if (!Weapons.IsValidIndex(WeaponIndex))
	{
		return;
	}

	if (ARQWeapon* PreviousWeapon = GetCurrentWeapon())
	{
		PreviousWeapon->SetEquipped(false);
	}

	CurrentWeaponIndex = WeaponIndex;
	Weapons[CurrentWeaponIndex]->SetEquipped(true);
	OnWeaponChanged.Broadcast(Weapons[CurrentWeaponIndex]);
}

void ARQCharacter::NextWeapon()
{
	if (Weapons.Num() > 1 && IsAlive())
	{
		EquipWeapon((CurrentWeaponIndex + 1) % Weapons.Num());
	}
}

void ARQCharacter::Fire()
{
	if (!CanAct())
	{
		return;
	}

	if (ARQWeapon* Weapon = GetCurrentWeapon())
	{
		Weapon->TryFire();
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Damage & death
// ---------------------------------------------------------------------------------------------------------------------

bool ARQCharacter::ReceiveHealth(float Amount)
{
	return HealthComponent->Heal(Amount);
}

bool ARQCharacter::ReceiveArmor(float Amount)
{
	return HealthComponent->AddArmor(Amount);
}

bool ARQCharacter::ReceiveWeapon(TSubclassOf<ARQWeapon> WeaponClass)
{
	return IsAlive() && AddWeapon(WeaponClass);
}

bool ARQCharacter::IsAlive() const
{
	return HealthComponent && HealthComponent->IsAlive();
}

float ARQCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (EventInstigator && EventInstigator == GetController())
	{
		DamageAmount *= SelfDamageScale;
	}

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (IsAlive())
	{
		ApplyDamageMomentum(ActualDamage, DamageEvent, EventInstigator ? EventInstigator->GetPawn() : nullptr, DamageCauser);
	}

	return ActualDamage;
}

void ARQCharacter::HandleDeath(URQHealthComponent* DeadHealthComponent, AController* Killer)
{
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GetMesh()->SetOwnerNoSee(false);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);

	if (ARQWeapon* Weapon = GetCurrentWeapon())
	{
		Weapon->SetEquipped(false);
	}
}
