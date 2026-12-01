#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/RQRoundTypes.h"
#include "RQHUDWidget.generated.h"

class ARQCharacter;
class ARQGameState;
class ARQPlayerState;
class ARQWeapon;
class URQHealthComponent;
class UTextBlock;

/**
 * HUD logic: listens to the GameState and formats the texts.
 * The layout lives in WBP_HUD, which must contain TextBlocks named exactly like the BindWidget properties below.
 */
UCLASS(Abstract)
class REQUAKE_API URQHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "ReQuake|HUD")
	void OnAnnouncementChanged(const FText& Announcement);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RoundText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TimerText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoreText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AnnouncementText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> WeaponText;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|HUD", meta = (ClampMin = "0.05", Units = "Seconds"))
	float TimerRefreshInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "ReQuake|HUD", meta = (ClampMin = "0.1", Units = "Seconds"))
	float FightAnnouncementDuration = 1.f;

private:
	UFUNCTION()
	void HandleRoundPhaseChanged(ERQRoundPhase NewPhase, int32 RoundNumber);

	UFUNCTION()
	void HandleScoreChanged();

	UFUNCTION()
	void HandleMatchEnded(ARQPlayerState* Winner);

	void HandlePawnChanged(APawn* NewPawn);
	void UnbindFromPawn();

	UFUNCTION()
	void HandleHealthChanged(URQHealthComponent* HealthComponent, float Health, float Armor);

	UFUNCTION()
	void HandleWeaponChanged(ARQWeapon* NewWeapon);

	void RefreshTimer();
	void SetAnnouncement(const FText& Announcement);
	void ClearAnnouncement();
	ARQPlayerState* GetLocalPlayerState() const;

	TWeakObjectPtr<ARQGameState> CachedGameState;
	TWeakObjectPtr<ARQCharacter> BoundCharacter;
	TWeakObjectPtr<URQHealthComponent> BoundHealth;
	FDelegateHandle PawnChangedHandle;
	FTimerHandle TimerRefreshHandle;
	FTimerHandle AnnouncementClearHandle;
	int32 LastDisplayedSeconds = INDEX_NONE;
};
