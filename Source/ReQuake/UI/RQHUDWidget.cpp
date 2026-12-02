#include "UI/RQHUDWidget.h"

#include "Characters/RQCharacter.h"
#include "Components/RQHealthComponent.h"
#include "Components/TextBlock.h"
#include "Core/RQGameInstance.h"
#include "Core/RQGameState.h"
#include "Core/RQPlayerController.h"
#include "Core/RQPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ReQuake.h"
#include "TimerManager.h"
#include "Weapons/RQWeapon.h"

#define LOCTEXT_NAMESPACE "RQHUDWidget"

void URQHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ARQPlayerController* RQController = Cast<ARQPlayerController>(GetOwningPlayer()))
	{
		PawnChangedHandle = RQController->OnControlledPawnChanged.AddUObject(this, &URQHUDWidget::HandlePawnChanged);
		HandlePawnChanged(RQController->GetPawn());
	}

	UWorld* World = GetWorld();
	ARQGameState* RQGameState = World ? World->GetGameState<ARQGameState>() : nullptr;
	if (!RQGameState)
	{
		UE_LOG(LogReQuake, Warning, TEXT("%s: no ARQGameState available."), *GetName());
		return;
	}

	CachedGameState = RQGameState;
	RQGameState->OnRoundPhaseChanged.AddUniqueDynamic(this, &URQHUDWidget::HandleRoundPhaseChanged);
	RQGameState->OnScoreChanged.AddUniqueDynamic(this, &URQHUDWidget::HandleScoreChanged);
	RQGameState->OnMatchEnded.AddUniqueDynamic(this, &URQHUDWidget::HandleMatchEnded);

	HandleRoundPhaseChanged(RQGameState->GetRoundPhase(), RQGameState->GetRoundNumber());

	World->GetTimerManager().SetTimer(TimerRefreshHandle, this, &URQHUDWidget::RefreshTimer, TimerRefreshInterval, true);
}

void URQHUDWidget::NativeDestruct()
{
	if (ARQPlayerController* RQController = Cast<ARQPlayerController>(GetOwningPlayer()))
	{
		RQController->OnControlledPawnChanged.Remove(PawnChangedHandle);
	}
	UnbindFromPawn();

	if (ARQGameState* RQGameState = CachedGameState.Get())
	{
		RQGameState->OnRoundPhaseChanged.RemoveAll(this);
		RQGameState->OnScoreChanged.RemoveAll(this);
		RQGameState->OnMatchEnded.RemoveAll(this);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimerRefreshHandle);
		World->GetTimerManager().ClearTimer(AnnouncementClearHandle);
	}

	Super::NativeDestruct();
}

void URQHUDWidget::HandleRoundPhaseChanged(ERQRoundPhase NewPhase, int32 RoundNumber)
{
	const ARQGameState* RQGameState = CachedGameState.Get();
	if (!RQGameState)
	{
		return;
	}

	RoundText->SetText(RoundNumber > 0 ? FText::Format(LOCTEXT("RoundFormat", "ROUND {0}"), RoundNumber) : FText::GetEmpty());

	switch (NewPhase)
	{
	case ERQRoundPhase::Countdown:
		SetAnnouncement(FText::Format(LOCTEXT("RoundStartFormat", "ROUND {0}"), RoundNumber));
		break;

	case ERQRoundPhase::Playing:
		SetAnnouncement(LOCTEXT("Fight", "FIGHT!"));
		GetWorld()->GetTimerManager().SetTimer(AnnouncementClearHandle, this, &URQHUDWidget::ClearAnnouncement, FightAnnouncementDuration, false);
		break;

	case ERQRoundPhase::RoundOver:
	{
		const ARQPlayerState* Winner = RQGameState->GetRoundWinner();
		if (!Winner)
		{
			SetAnnouncement(LOCTEXT("RoundDraw", "DRAW"));
		}
		else
		{
			SetAnnouncement(Winner == GetLocalPlayerState() ? LOCTEXT("RoundWon", "ROUND WON") : LOCTEXT("RoundLost", "ROUND LOST"));
		}
		break;
	}

	default:
		ClearAnnouncement();
		break;
	}

	HandleScoreChanged();

	LastDisplayedSeconds = INDEX_NONE;
	RefreshTimer();
}

void URQHUDWidget::HandleScoreChanged()
{
	const ARQGameState* RQGameState = CachedGameState.Get();
	const ARQPlayerState* LocalState = GetLocalPlayerState();
	const ARQPlayerState* OpponentState = RQGameState ? RQGameState->FindOpponentOf(LocalState) : nullptr;

	const int32 LocalRounds = LocalState ? LocalState->GetRoundsWon() : 0;
	const int32 OpponentRounds = OpponentState ? OpponentState->GetRoundsWon() : 0;

	// Session score (matches won), kept by the GameInstance across rematches.
	const URQGameInstance* RQGameInstance = Cast<URQGameInstance>(GetGameInstance());
	const int32 LocalMatches = RQGameInstance && LocalState ? RQGameInstance->GetMatchesWon(LocalState->GetPlayerSlot()) : 0;
	const int32 OpponentMatches = RQGameInstance && OpponentState ? RQGameInstance->GetMatchesWon(OpponentState->GetPlayerSlot()) : 0;

	ScoreText->SetText(FText::Format(LOCTEXT("ScoreFormat", "YOU {0} - {1} OPPONENT\nMATCHES {2} - {3}"), LocalRounds, OpponentRounds, LocalMatches, OpponentMatches));
}

void URQHUDWidget::HandleMatchEnded(ARQPlayerState* Winner)
{
	GetWorld()->GetTimerManager().ClearTimer(AnnouncementClearHandle);
	SetAnnouncement(Winner && Winner == GetLocalPlayerState() ? LOCTEXT("Victory", "VICTORY") : LOCTEXT("Defeat", "DEFEAT"));
	HandleScoreChanged();
}

void URQHUDWidget::HandlePawnChanged(APawn* NewPawn)
{
	UnbindFromPawn();

	if (ARQCharacter* Character = Cast<ARQCharacter>(NewPawn))
	{
		BoundCharacter = Character;
		Character->OnWeaponChanged.AddUniqueDynamic(this, &URQHUDWidget::HandleWeaponChanged);
		HandleWeaponChanged(Character->GetCurrentWeapon());
	}
	else
	{
		WeaponText->SetText(FText::GetEmpty());
	}

	if (URQHealthComponent* Health = NewPawn ? NewPawn->FindComponentByClass<URQHealthComponent>() : nullptr)
	{
		BoundHealth = Health;
		Health->OnHealthChanged.AddUniqueDynamic(this, &URQHUDWidget::HandleHealthChanged);
		HandleHealthChanged(Health, Health->GetHealth(), Health->GetArmor());
	}
	else
	{
		HealthText->SetText(FText::GetEmpty());
	}
}

void URQHUDWidget::UnbindFromPawn()
{
	if (ARQCharacter* Character = BoundCharacter.Get())
	{
		Character->OnWeaponChanged.RemoveAll(this);
	}

	if (URQHealthComponent* Health = BoundHealth.Get())
	{
		Health->OnHealthChanged.RemoveAll(this);
	}

	BoundCharacter.Reset();
	BoundHealth.Reset();
}

void URQHUDWidget::HandleHealthChanged(URQHealthComponent* HealthComponent, float Health, float Armor)
{
	HealthText->SetText(FText::Format(LOCTEXT("VitalsFormat", "HP {0}   ARMOR {1}"), FMath::CeilToInt(Health), FMath::CeilToInt(Armor)));
}

void URQHUDWidget::HandleWeaponChanged(ARQWeapon* NewWeapon)
{
	WeaponText->SetText(NewWeapon ? NewWeapon->GetDisplayName() : FText::GetEmpty());
}

void URQHUDWidget::RefreshTimer()
{
	const ARQGameState* RQGameState = CachedGameState.Get();
	if (!RQGameState)
	{
		return;
	}

	const ERQRoundPhase Phase = RQGameState->GetRoundPhase();
	const int32 Seconds = FMath::CeilToInt(RQGameState->GetPhaseTimeRemaining());

	if (Seconds == LastDisplayedSeconds)
	{
		return;
	}
	LastDisplayedSeconds = Seconds;

	switch (Phase)
	{
	case ERQRoundPhase::Countdown:
		TimerText->SetText(FText::AsNumber(Seconds));
		break;

	case ERQRoundPhase::Playing:
		TimerText->SetText(FText::FromString(FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60)));
		break;

	case ERQRoundPhase::RoundOver:
		break;

	default:
		TimerText->SetText(FText::GetEmpty());
		break;
	}
}

void URQHUDWidget::SetAnnouncement(const FText& Announcement)
{
	AnnouncementText->SetText(Announcement);
	OnAnnouncementChanged(Announcement);
}

void URQHUDWidget::ClearAnnouncement()
{
	SetAnnouncement(FText::GetEmpty());
}

ARQPlayerState* URQHUDWidget::GetLocalPlayerState() const
{
	const APlayerController* OwningController = GetOwningPlayer();
	return OwningController ? OwningController->GetPlayerState<ARQPlayerState>() : nullptr;
}

#undef LOCTEXT_NAMESPACE
