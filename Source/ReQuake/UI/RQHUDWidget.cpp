#include "UI/RQHUDWidget.h"

#include "Components/TextBlock.h"
#include "Core/RQGameState.h"
#include "Core/RQPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ReQuake.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "RQHUDWidget"

void URQHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UWorld* World = GetWorld();
	ARQGameState* RQGameState = World ? World->GetGameState<ARQGameState>() : nullptr;
	if (!RQGameState)
	{
		// Always valid in standalone. In a networked build the GameState may replicate after the HUD is created:
		// binding would then have to be retried once it arrives.
		UE_LOG(LogReQuake, Warning, TEXT("%s: no ARQGameState available."), *GetName());
		return;
	}

	CachedGameState = RQGameState;
	RQGameState->OnRoundPhaseChanged.AddUniqueDynamic(this, &URQHUDWidget::HandleRoundPhaseChanged);
	RQGameState->OnScoreChanged.AddUniqueDynamic(this, &URQHUDWidget::HandleScoreChanged);
	RQGameState->OnMatchEnded.AddUniqueDynamic(this, &URQHUDWidget::HandleMatchEnded);

	// The widget may be created after the match has started: sync with the current state.
	HandleRoundPhaseChanged(RQGameState->GetRoundPhase(), RQGameState->GetRoundNumber());

	World->GetTimerManager().SetTimer(TimerRefreshHandle, this, &URQHUDWidget::RefreshTimer, TimerRefreshInterval, true);
}

void URQHUDWidget::NativeDestruct()
{
	// Unbind explicitly: the GameState outlives this widget's Slate representation.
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

	// Cheap and robust: the score may have changed in the same update as the phase.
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

	ScoreText->SetText(FText::Format(LOCTEXT("ScoreFormat", "YOU {0} - {1} OPPONENT"), LocalRounds, OpponentRounds));
}

void URQHUDWidget::HandleMatchEnded(ARQPlayerState* Winner)
{
	GetWorld()->GetTimerManager().ClearTimer(AnnouncementClearHandle);
	SetAnnouncement(Winner && Winner == GetLocalPlayerState() ? LOCTEXT("Victory", "VICTORY") : LOCTEXT("Defeat", "DEFEAT"));
	HandleScoreChanged();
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

	// Only touch the widget when the displayed value actually changes.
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
