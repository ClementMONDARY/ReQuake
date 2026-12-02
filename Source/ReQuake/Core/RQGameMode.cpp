#include "Core/RQGameMode.h"

#include "Arena/RQArenaSubsystem.h"
#include "Characters/RQCharacter.h"
#include "Components/RQHealthComponent.h"
#include "Core/RQGameInstance.h"
#include "Core/RQGameState.h"
#include "Core/RQPlayerController.h"
#include "Core/RQPlayerState.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "ReQuake.h"
#include "TimerManager.h"

ARQGameMode::ARQGameMode()
{
	DefaultPawnClass = ARQCharacter::StaticClass();
	PlayerControllerClass = ARQPlayerController::StaticClass();
	GameStateClass = ARQGameState::StaticClass();
	PlayerStateClass = ARQPlayerState::StaticClass();
}

// ---------------------------------------------------------------------------------------------------------------------
// Players
// ---------------------------------------------------------------------------------------------------------------------

void ARQGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (bCreateLocalOpponent)
	{
		CreateMissingLocalPlayers();
	}
}

void ARQGameMode::CreateMissingLocalPlayers()
{
	if (GetNetMode() != NM_Standalone)
	{
		return;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance)
	{
		return;
	}

	for (int32 PlayerIndex = GameInstance->GetNumLocalPlayers(); PlayerIndex < PlayersPerMatch; ++PlayerIndex)
	{
		const APlayerController* NewController = UGameplayStatics::CreatePlayer(this, -1, true);
		if (NewController)
		{
			UE_LOG(LogReQuake, Log, TEXT("Local player %d created (%s)."), PlayerIndex, *GetNameSafe(NewController));
		}
		else
		{
			UE_LOG(LogReQuake, Warning, TEXT("Failed to create local player %d."), PlayerIndex);
		}
	}
}

void ARQGameMode::PostLogin(APlayerController* NewPlayer)
{
	if (ARQPlayerState* RQPlayerState = NewPlayer ? NewPlayer->GetPlayerState<ARQPlayerState>() : nullptr)
	{
		RQPlayerState->SetPlayerSlot(NextPlayerSlot++);
	}

	Super::PostLogin(NewPlayer);
}

bool ARQGameMode::ReadyToStartMatch_Implementation()
{
	return GetNumPlayers() >= PlayersPerMatch;
}

// ---------------------------------------------------------------------------------------------------------------------
// Spawning
// ---------------------------------------------------------------------------------------------------------------------

bool ARQGameMode::ShouldSpawnAtStartSpot(AController* Player)
{
	return false;
}

AActor* ARQGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const ARQPlayerState* RQPlayerState = Player ? Player->GetPlayerState<ARQPlayerState>() : nullptr;
	if (!RQPlayerState || RQPlayerState->GetPlayerSlot() == INDEX_NONE)
	{
		return Super::ChoosePlayerStart_Implementation(Player);
	}

	const bool bUseSideA = ((RQPlayerState->GetPlayerSlot() + CurrentRound) % 2) == 1;
	const FName WantedTag = bUseSideA ? SpawnTagA : SpawnTagB;

	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == WantedTag)
		{
			return *It;
		}
	}

	UE_LOG(LogReQuake, Warning, TEXT("No PlayerStart tagged '%s' found, falling back to default selection."), *WantedTag.ToString());
	return Super::ChoosePlayerStart_Implementation(Player);
}

void ARQGameMode::RestartPlayer(AController* NewPlayer)
{
	Super::RestartPlayer(NewPlayer);

	const APawn* NewPawn = NewPlayer ? NewPlayer->GetPawn() : nullptr;
	if (URQHealthComponent* Health = NewPawn ? NewPawn->FindComponentByClass<URQHealthComponent>() : nullptr)
	{
		Health->OnDeath.AddUniqueDynamic(this, &ARQGameMode::HandlePawnDeath);
	}
}

void ARQGameMode::HandlePawnDeath(URQHealthComponent* HealthComponent, AController* Killer)
{
	const APawn* VictimPawn = HealthComponent ? Cast<APawn>(HealthComponent->GetOwner()) : nullptr;
	NotifyPlayerKilled(VictimPawn ? VictimPawn->GetController() : nullptr, Killer);
}

void ARQGameMode::RespawnAllPlayers()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		if (!PlayerController)
		{
			continue;
		}

		if (APawn* OldPawn = PlayerController->GetPawn())
		{
			PlayerController->UnPossess();
			OldPawn->Destroy();
		}

		RestartPlayer(PlayerController);
	}
}

void ARQGameMode::SetPlayersMovementLocked(bool bLocked)
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		if (!PlayerController)
		{
			continue;
		}

		if (bLocked)
		{
			if (!PlayerController->IsMoveInputIgnored())
			{
				PlayerController->SetIgnoreMoveInput(true);
			}
		}
		else
		{
			PlayerController->ResetIgnoreMoveInput();
		}
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Match flow
// ---------------------------------------------------------------------------------------------------------------------

void ARQGameMode::HandleMatchHasStarted()
{
	CurrentRound = 1;

	Super::HandleMatchHasStarted();

	EnterPhase(ERQRoundPhase::Countdown);
}

void ARQGameMode::FinishMatch(ARQPlayerState* Winner)
{
	CurrentPhase = ERQRoundPhase::None;

	if (ARQGameState* RQGameState = GetRQGameState())
	{
		RQGameState->SetMatchWinner(Winner);
	}

	UE_LOG(LogReQuake, Log, TEXT("Match won by player %d."), Winner ? Winner->GetPlayerSlot() : INDEX_NONE);

	// The session score must survive RestartGame(): only the GameInstance outlives the map reload.
	if (URQGameInstance* RQGameInstance = GetGameInstance<URQGameInstance>())
	{
		RQGameInstance->RecordMatchWin(Winner ? Winner->GetPlayerSlot() : INDEX_NONE);
	}

	EndMatch();
}

void ARQGameMode::HandleMatchHasEnded()
{
	Super::HandleMatchHasEnded();

	SetPlayersMovementLocked(true);
	GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ARQGameMode::OnPostMatchTimerElapsed, PostMatchDuration, false);
}

void ARQGameMode::OnPostMatchTimerElapsed()
{
	RestartGame();
}

// ---------------------------------------------------------------------------------------------------------------------
// Round flow
// ---------------------------------------------------------------------------------------------------------------------

void ARQGameMode::EnterPhase(ERQRoundPhase NewPhase, ARQPlayerState* RoundWinner)
{
	CurrentPhase = NewPhase;
	SetPlayersMovementLocked(NewPhase != ERQRoundPhase::Playing);

	const float Duration = GetPhaseDuration(NewPhase);

	if (ARQGameState* RQGameState = GetRQGameState())
	{
		RQGameState->SetRoundPhase(NewPhase, CurrentRound, RQGameState->GetServerWorldTimeSeconds() + Duration, RoundWinner);
	}

	GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ARQGameMode::OnPhaseTimerElapsed, Duration, false);

	UE_LOG(LogReQuake, Log, TEXT("Round %d: entering %s (%.1fs)."), CurrentRound, *UEnum::GetValueAsString(NewPhase), Duration);
}

void ARQGameMode::OnPhaseTimerElapsed()
{
	switch (CurrentPhase)
	{
	case ERQRoundPhase::Countdown:
		EnterPhase(ERQRoundPhase::Playing);
		break;

	case ERQRoundPhase::Playing:
		EndRound(DetermineTimeoutWinner());
		break;

	case ERQRoundPhase::RoundOver:
		StartNextRound();
		break;

	default:
		break;
	}
}

void ARQGameMode::NotifyPlayerKilled(AController* Victim, AController* Killer)
{
	if (CurrentPhase != ERQRoundPhase::Playing)
	{
		return;
	}

	ARQPlayerState* VictimState = Victim ? Victim->GetPlayerState<ARQPlayerState>() : nullptr;
	ARQPlayerState* KillerState = Killer ? Killer->GetPlayerState<ARQPlayerState>() : nullptr;

	if (KillerState && KillerState != VictimState)
	{
		KillerState->AddKill();
	}

	const ARQGameState* RQGameState = GetRQGameState();
	EndRound(RQGameState ? RQGameState->FindOpponentOf(VictimState) : nullptr);
}

void ARQGameMode::EndRound(ARQPlayerState* Winner)
{
	if (CurrentPhase != ERQRoundPhase::Playing)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);

	if (Winner)
	{
		Winner->AddRoundWin();

		if (Winner->GetRoundsWon() >= RoundsToWin)
		{
			FinishMatch(Winner);
			return;
		}
	}

	EnterPhase(ERQRoundPhase::RoundOver, Winner);
}

void ARQGameMode::StartNextRound()
{
	++CurrentRound;

	// The arena goes back to its initial state before the players respawn into it.
	if (URQArenaSubsystem* Arena = GetWorld()->GetSubsystem<URQArenaSubsystem>())
	{
		Arena->ResetArena();
	}

	RespawnAllPlayers();

	EnterPhase(ERQRoundPhase::Countdown);
}

ARQPlayerState* ARQGameMode::DetermineTimeoutWinner() const
{
	ARQPlayerState* BestPlayer = nullptr;
	float BestHealth = -1.f;
	bool bTie = false;

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		const URQHealthComponent* Health = Pawn ? Pawn->FindComponentByClass<URQHealthComponent>() : nullptr;
		const float CurrentHealth = Health ? Health->GetHealth() : 0.f;

		if (CurrentHealth > BestHealth)
		{
			BestHealth = CurrentHealth;
			BestPlayer = PlayerController->GetPlayerState<ARQPlayerState>();
			bTie = false;
		}
		else if (FMath::IsNearlyEqual(CurrentHealth, BestHealth))
		{
			bTie = true;
		}
	}

	return bTie ? nullptr : BestPlayer;
}

float ARQGameMode::GetPhaseDuration(ERQRoundPhase Phase) const
{
	switch (Phase)
	{
	case ERQRoundPhase::Countdown:	return CountdownDuration;
	case ERQRoundPhase::Playing:	return RoundDuration;
	case ERQRoundPhase::RoundOver:	return RoundOverDuration;
	default:						return 0.f;
	}
}

ARQGameState* ARQGameMode::GetRQGameState() const
{
	return GetGameState<ARQGameState>();
}
