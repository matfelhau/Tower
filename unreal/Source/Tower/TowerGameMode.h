// Unreal-laget: gir styring og tid til spillkjernen i Core/, og viser bildet og spiller lyden den lager.
#pragma once

#include <memory>
#include <vector>

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "TowerGameMode.generated.h"

namespace tower { class Dev; class Game; }
class UTexture2D;

using FTowerGamePtr = TSharedPtr<tower::Game, ESPMode::ThreadSafe>;

/** Henter lyden fra spillkjernen på lydtråden. */
UCLASS()
class UTowerSynth : public USynthComponent
{
	GENERATED_BODY()

public:
	/** Settes før Start. Lydtråden har sin egen referanse, så kjernen lever til den siste lyden er ferdig. */
	FTowerGamePtr Game;

protected:
	virtual bool Init(int32& InSampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	int32 Rate = 48000;
};

UCLASS()
class ATowerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATowerController();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float DeltaTime) override;

	FTowerGamePtr Game;

	/** Spillbildet i lav oppløsning, og laget med tekst og knapper. */
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Picture;
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Overlay;

	UPROPERTY()
	TObjectPtr<UTexture2D> HeroPicture;

	static constexpr int32 HeroSize = 256;
	std::vector<uint32> HeroPixels;

private:
	UPROPERTY()
	TObjectPtr<UTowerSynth> Synth;

	double LastMouseX = -1, LastMouseY = -1;
	bool bHadFocus = true;

	FString SavePath() const;
	bool AdoptOldSave() const;
	/** Lagringen finnes, men kunne ikke leses. Da skrives det aldri til den i denne økten. */
	bool bKeepSave = false;
	std::shared_ptr<tower::Dev> DevPanel;
	/** Når en mislykket lagring skal prøves igjen, i sekunder. 0 er aldri. */
	double StoreAgain = 0;
	void Store();
	static void Upload(TObjectPtr<UTexture2D>& Texture, int32 Width, int32 Height, const uint32* Pixels);
};

UCLASS()
class ATowerHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};

UCLASS()
class ATowerGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATowerGameMode();
};
