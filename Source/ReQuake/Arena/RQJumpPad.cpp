#include "Arena/RQJumpPad.h"

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ARQJumpPad::ARQJumpPad()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->InitBoxExtent(FVector(60.f, 60.f, 20.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
	SetRootComponent(Trigger);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

#if WITH_EDITORONLY_DATA
	// Returns null outside the editor: the component simply does not exist in a packaged game.
	TrajectoryPreview = CreateEditorOnlyDefaultSubobject<USplineComponent>(TEXT("TrajectoryPreview"));
	if (TrajectoryPreview)
	{
		TrajectoryPreview->SetupAttachment(Trigger);
		TrajectoryPreview->SetHiddenInGame(true);
	}
#endif
}

void ARQJumpPad::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ARQJumpPad::OnTriggerBeginOverlap);
}

bool ARQJumpPad::ComputeLaunchVelocity(const FVector& Start, float HalfHeight, float GravityZ, FVector& OutVelocity) const
{
	// The target is authored relative to the pad (rotates and moves with it), the physics happen in world space.
	const FVector End = GetActorTransform().TransformPosition(TargetLocation) + FVector(0.f, 0.f, HalfHeight);

	// Engine helper: solves the ballistic arc between two points for a given gravity and arc shape.
	return UGameplayStatics::SuggestProjectileVelocity_CustomArc(this, OutVelocity, Start, End, GravityZ, ArcParam);
}

void ARQJumpPad::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character || !HasAuthority())
	{
		return;
	}

	// The real character's gravity and capsule are used at runtime: the preview values only serve the editor.
	const float GravityZ = Character->GetCharacterMovement()->GetGravityZ();
	const float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FVector LaunchVelocity;
	if (ComputeLaunchVelocity(Character->GetActorLocation(), HalfHeight, GravityZ, LaunchVelocity))
	{
		// Override both axes: the arrival point must not depend on the speed the player had when stepping on the pad.
		Character->LaunchCharacter(LaunchVelocity, true, true);
		OnActorLaunched(Character, LaunchVelocity);
	}
}

#if WITH_EDITOR
void ARQJumpPad::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Only the properties that shape the trajectory trigger a rebuild.
	const FName PropertyName = PropertyChangedEvent.GetMemberPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ARQJumpPad, TargetLocation)
		|| PropertyName == GET_MEMBER_NAME_CHECKED(ARQJumpPad, ArcParam)
		|| PropertyName == GET_MEMBER_NAME_CHECKED(ARQJumpPad, PreviewGravityScale)
		|| PropertyName == GET_MEMBER_NAME_CHECKED(ARQJumpPad, PreviewCapsuleHalfHeight))
	{
		UpdateTrajectoryPreview();
	}
}

void ARQJumpPad::PostEditMove(bool bFinished)
{
	Super::PostEditMove(bFinished);

	// Moving or rotating the pad changes the arc relative to world gravity.
	UpdateTrajectoryPreview();
}

void ARQJumpPad::UpdateTrajectoryPreview()
{
	const UWorld* World = GetWorld();
	if (!TrajectoryPreview || !World)
	{
		return;
	}

	const float GravityZ = World->GetGravityZ() * PreviewGravityScale;
	const FVector Start = GetActorLocation() + FVector(0.f, 0.f, PreviewCapsuleHalfHeight);
	const FVector End = GetActorTransform().TransformPosition(TargetLocation) + FVector(0.f, 0.f, PreviewCapsuleHalfHeight);

	FVector Velocity;
	if (!ComputeLaunchVelocity(Start, PreviewCapsuleHalfHeight, GravityZ, Velocity))
	{
		TrajectoryPreview->ClearSplinePoints();
		return;
	}

	// Flight time from the horizontal distance (constant horizontal speed), then sample the parabola.
	const float HorizontalSpeed = FVector(Velocity.X, Velocity.Y, 0.f).Size();
	const float HorizontalDistance = FVector(End.X - Start.X, End.Y - Start.Y, 0.f).Size();
	const float FlightTime = HorizontalSpeed > KINDA_SMALL_NUMBER ? HorizontalDistance / HorizontalSpeed : 1.f;

	constexpr int32 SampleCount = 24;
	TArray<FVector> Points;
	Points.Reserve(SampleCount + 1);
	for (int32 Index = 0; Index <= SampleCount; ++Index)
	{
		const float Time = FlightTime * Index / SampleCount;
		const FVector WorldPoint = Start + Velocity * Time + FVector(0.f, 0.f, 0.5f * GravityZ * Time * Time);
		Points.Add(GetActorTransform().InverseTransformPosition(WorldPoint));
	}

	TrajectoryPreview->SetSplinePoints(Points, ESplineCoordinateSpace::Local, true);
}
#endif
