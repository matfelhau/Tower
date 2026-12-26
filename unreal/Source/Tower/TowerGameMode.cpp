#include "TowerGameMode.h"

#include "CanvasItem.h"
#include "Core/Dev.h"
#include "Core/TowerCore.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TextureResource.h"

DEFINE_LOG_CATEGORY_STATIC(LogTower, Log, All);

// ---------------------------------------------------------------- lyd
bool UTowerSynth::Init(int32& InSampleRate)
{
	NumChannels = 2;
	Rate = InSampleRate;
	return true;
}

int32 UTowerSynth::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	if (Game.IsValid())
	{
		Game->audio.render(OutAudio, NumSamples / NumChannels, NumChannels, Rate);
	}
	else
	{
		FMemory::Memzero(OutAudio, NumSamples * sizeof(float));
	}
	return NumSamples;
}

// ---------------------------------------------------------------- styring og bilde
ATowerController::ATowerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::None; // spillet tegner sin egen peker
	CurrentMouseCursor = EMouseCursor::None;
	Synth = CreateDefaultSubobject<UTowerSynth>(TEXT("Synth"));
	Synth->bAutoActivate = false;
	Synth->bAllowSpatialization = false;
}

/** Testkjøringer startes med -TowerTest. De får en egen lagringsfil, så fremgangen til den som spiller er i fred. */
static bool IsTestRun()
{
	return FParse::Param(FCommandLine::Get(), TEXT("TowerTest"));
}

/** Lagringen ligger i en fast mappe hos brukeren, så den er felles for alle utgaver. Mappenavnet skal ikke endres selv om spillet bytter navn. */
FString ATowerController::SavePath() const
{
	return FPaths::Combine(FPlatformProcess::UserSettingsDir(), TEXT("HollowSpire"), IsTestRun() ? TEXT("tower-save-test.txt") : TEXT("tower-save.txt"));
}

/** Utgavene til og med 0.0.4 lagret i sin egen mappe. Første gang kopieres den nyeste av dem hit. Den gamle filen røres ikke. Svarer usant hvis det fantes en, men den ikke lot seg kopiere. */
bool ATowerController::AdoptOldSave() const
{
	IFileManager& Files = IFileManager::Get();
	const FString Target = SavePath();
	if (Files.FileExists(*Target))
	{
		return true;
	}
	// Stoppet maskinen midt i et bytte, ligger fremgangen i en av disse
	for (const TCHAR* Ending : {TEXT(".new"), TEXT(".bak")})
	{
		FString Text;
		if (FFileHelper::LoadFileToString(Text, *(Target + Ending)) && Text.Contains(TEXT("souls=")))
		{
			const bool bSaved = Files.Copy(*Target, *(Target + Ending), false) == COPY_OK;
			UE_LOG(LogTower, Warning, TEXT("Lagring hentet fra %s: %s"), Ending, bSaved ? TEXT("ja") : TEXT("nei"));
			return bSaved;
		}
	}
	const FString Name = FPaths::GetCleanFilename(Target);
	TArray<FString> Found;
	Found.Add(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / Name));
	Found.Add(FPaths::Combine(FPlatformProcess::UserSettingsDir(), TEXT("Tower/Saved"), Name));
	// Bygg/<utgave>/Windows/Tower: se etter naboutgaver
	const FString Builds = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../../.."));
	TArray<FString> Folders;
	Files.FindFiles(Folders, *(Builds / TEXT("*")), false, true);
	for (const FString& Folder : Folders)
	{
		Found.Add(Builds / Folder / TEXT("Windows/Tower/Saved") / Name);
	}
	FString Best;
	FDateTime Newest = FDateTime::MinValue();
	for (const FString& File : Found)
	{
		if (Files.FileExists(*File) && Files.GetTimeStamp(*File) > Newest)
		{
			Newest = Files.GetTimeStamp(*File);
			Best = File;
		}
	}
	if (Best.IsEmpty())
	{
		return true;
	}
	Files.MakeDirectory(*FPaths::GetPath(Target), true);
	const bool bCopied = Files.Copy(*Target, *Best, false) == COPY_OK;
	UE_LOG(LogTower, Display, TEXT("Lagring kopiert fra %s: %s"), *Best, bCopied ? TEXT("ja") : TEXT("nei"));
	return bCopied;
}

void ATowerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);

	const FString DataPath = FPaths::ProjectContentDir() / TEXT("Tower/tower.bin");
	TArray<uint8> Data;
	if (!FFileHelper::LoadFileToArray(Data, *DataPath))
	{
		UE_LOG(LogTower, Error, TEXT("Fant ikke %s"), *DataPath);
		return;
	}

	FTowerGamePtr NewGame = MakeShared<tower::Game, ESPMode::ThreadSafe>();
	bKeepSave = !AdoptOldSave();
	FString Saved;
	if (FFileHelper::LoadFileToString(Saved, *SavePath()))
	{
		NewGame->save.read(TCHAR_TO_UTF8(*Saved));
		if (NewGame->save.version < tower::SaveVersion)
		{
			// Behold filen slik den var før denne utgaven løfter formatet
			const FString Before = FPaths::GetBaseFilename(SavePath(), false) + FString::Printf(TEXT(".v%d.txt"), NewGame->save.version);
			if (!IFileManager::Get().FileExists(*Before))
			{
				bKeepSave |= IFileManager::Get().Copy(*Before, *SavePath(), false) != COPY_OK;
			}
		}
	}
	else if (IFileManager::Get().FileExists(*SavePath()))
	{
		bKeepSave = true;
	}
	if (bKeepSave)
	{
		UE_LOG(LogTower, Warning, TEXT("Lagringen kunne ikke leses, og blir ikke rørt i denne økten"));
	}
	if (!NewGame->init(Data.GetData(), static_cast<size_t>(Data.Num()), FPlatformTime::Cycles()))
	{
		UE_LOG(LogTower, Error, TEXT("Kunne ikke lese %s"), *DataPath);
		return;
	}
	const FString LookPath = FPaths::ProjectContentDir() / TEXT("Tower/gear.bin");
	TArray<uint8> Look;
	if (!FFileHelper::LoadFileToArray(Look, *LookPath) || !NewGame->loadLook(Look.GetData(), static_cast<size_t>(Look.Num())))
	{
		UE_LOG(LogTower, Error, TEXT("Kunne ikke lese %s, gear vises ikke på figuren"), *LookPath);
	}
	const FString SoundPath = FPaths::ProjectContentDir() / TEXT("Tower/sound.bin");
	TArray<uint8> Sound;
	if (!FFileHelper::LoadFileToArray(Sound, *SoundPath) || !NewGame->audio.load(Sound.GetData(), static_cast<size_t>(Sound.Num())))
	{
		UE_LOG(LogTower, Error, TEXT("Kunne ikke lese %s, spillet går uten lyd"), *SoundPath);
	}
	Game = NewGame;
	Synth->Game = NewGame;
	Synth->Start();
	if (IsTestRun())
	{
		DevPanel = std::make_shared<tower::Dev>();
		FString Do;
		if (FParse::Value(FCommandLine::Get(), TEXT("TowerDo="), Do, false))
		{
			DevPanel->command(*Game, TCHAR_TO_UTF8(*Do));
		}
	}
	UE_LOG(LogTower, Display, TEXT("Tårnet er klart"));
}

void ATowerController::EndPlay(const EEndPlayReason::Type Reason)
{
	Store();
	Synth->Stop();
	Super::EndPlay(Reason);
}

void ATowerController::Store()
{
	if (Game.IsValid())
	{
		Game->saveDirty = false;
		if (bKeepSave)
		{
			return;
		}
		// Skriv ved siden av og bytt til slutt. Forrige lagring beholdes som .bak, så det alltid finnes en hel fil.
		IFileManager& Files = IFileManager::Get();
		const FString Path = SavePath(), Fresh = Path + TEXT(".new");
		bool bStored = FFileHelper::SaveStringToFile(FString(UTF8_TO_TCHAR(Game->save.write().c_str())), *Fresh, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		if (bStored && Files.FileExists(*Path))
		{
			bStored = Files.Copy(*(Path + TEXT(".bak")), *Path, true) == COPY_OK;
		}
		bStored = bStored && Files.Move(*Path, *Fresh, true);
		if (!bStored)
		{
			UE_LOG(LogTower, Warning, TEXT("Kunne ikke lagre, prøver igjen"));
			StoreAgain = FPlatformTime::Seconds() + 5;
		}
	}
}

void ATowerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	int32 Width = 0, Height = 0;
	GetViewportSize(Width, Height);
	if (!Game.IsValid() || Width < 1 || Height < 1)
	{
		return;
	}
	Game->resize(Width, Height);
	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Game->full = GEngine->GameViewport && GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->IsFullscreen();
		if (Game->flipFull)
		{
			// Fullskjerm uten ramme i skjermens egen størrelse, og tilbake til et vindu på to tredeler
			const FIntPoint Desktop = Settings->GetDesktopResolution();
			Settings->SetFullscreenMode(Game->full ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen);
			Settings->SetScreenResolution(Game->full ? Desktop * 2 / 3 : Desktop);
			Settings->ApplySettings(false);
			Settings->SaveSettings();
		}
	}
	Game->flipFull = false;

	auto Held = [this](const FKey& A, const FKey& B) { return IsInputKeyDown(A) || IsInputKeyDown(B); };
	auto Hit = [this](std::initializer_list<FKey> Keys)
	{
		for (const FKey& Key : Keys)
		{
			if (WasInputKeyJustPressed(Key)) { return true; }
		}
		return false;
	};

	tower::Input In;
	const double PadX = GetInputAnalogKeyState(EKeys::Gamepad_LeftX), PadY = GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	const bool bPadAttack = IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	In.moveX = PadX + Held(EKeys::D, EKeys::Right) - Held(EKeys::A, EKeys::Left);
	In.moveY = PadY + Held(EKeys::W, EKeys::Up) - Held(EKeys::S, EKeys::Down);
	In.attack = IsInputKeyDown(EKeys::SpaceBar) || bPadAttack;
	In.attackByMouse = IsInputKeyDown(EKeys::LeftMouseButton);
	In.dash = Hit({EKeys::LeftShift, EKeys::RightShift, EKeys::RightMouseButton, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_RightShoulder});
	In.pause = Hit({EKeys::Escape, EKeys::P, EKeys::Gamepad_Special_Right});
	In.open[0] = Hit({EKeys::C, EKeys::Gamepad_Special_Left});
	In.open[1] = Hit({EKeys::T});
	In.open[2] = Hit({EKeys::J});
	In.open[3] = Hit({EKeys::M, EKeys::Tab});
	In.open[4] = Hit({EKeys::L});
	In.tabLeft = Hit({EKeys::Q, EKeys::Gamepad_LeftShoulder});
	In.tabRight = Hit({EKeys::E, EKeys::Gamepad_RightShoulder});
	In.zoom = Hit({EKeys::Z, EKeys::MouseScrollUp, EKeys::MouseScrollDown, EKeys::Gamepad_FaceButton_Left});
	In.use = Hit({EKeys::E, EKeys::Enter, EKeys::Gamepad_FaceButton_Top});
	In.cast[0] = Hit({EKeys::Q, EKeys::Gamepad_LeftShoulder});
	In.cast[1] = Hit({EKeys::R, EKeys::Gamepad_LeftTrigger});
	In.cast[2] = Hit({EKeys::F, EKeys::Gamepad_RightTrigger});
	In.digit[0] = Hit({EKeys::One});
	In.digit[1] = Hit({EKeys::Two});
	In.digit[2] = Hit({EKeys::Three});
	In.up = Hit({EKeys::W, EKeys::Up, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up});
	In.down = Hit({EKeys::S, EKeys::Down, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down});
	In.left = Hit({EKeys::A, EKeys::Left, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left});
	In.right = Hit({EKeys::D, EKeys::Right, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right});
	In.accept = Hit({EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom});
	In.back = Hit({EKeys::Escape, EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right});
	In.click = Hit({EKeys::LeftMouseButton});
	// Bokstaver til navnet på et oppsett. Spillet ser bare på dem mens noe får navn
	In.erase = Hit({EKeys::BackSpace});
	static const FKey Letters[] = {EKeys::A, EKeys::B, EKeys::C, EKeys::D, EKeys::E, EKeys::F, EKeys::G, EKeys::H, EKeys::I, EKeys::J, EKeys::K, EKeys::L, EKeys::M, EKeys::N, EKeys::O, EKeys::P, EKeys::Q, EKeys::R, EKeys::S, EKeys::T, EKeys::U, EKeys::V, EKeys::W, EKeys::X, EKeys::Y, EKeys::Z};
	static const FKey Digits[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
	const bool bShift = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
	for (int32 I = 0; I < 26; I++) { if (WasInputKeyJustPressed(Letters[I])) { In.typed += static_cast<char>((bShift ? 'A' : 'a') + I); } }
	for (int32 I = 0; I < 10; I++) { if (WasInputKeyJustPressed(Digits[I])) { In.typed += static_cast<char>('0' + I); } }
	if (WasInputKeyJustPressed(EKeys::SpaceBar)) { In.typed += ' '; }
	if (WasInputKeyJustPressed(EKeys::Apostrophe)) { In.typed += '\''; }
	if (WasInputKeyJustPressed(EKeys::Hyphen)) { In.typed += '-'; }
	In.usesPad = Hit({EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right})
		|| bPadAttack || FMath::Abs(PadX) + FMath::Abs(PadY) > 0.3;

	// Musen måles i spillets egne piksler, for bildet kan stikke noen piksler utenfor vinduet.
	float MouseX = 0, MouseY = 0;
	if (GetMousePosition(MouseX, MouseY))
	{
		In.mouseMoved = LastMouseX >= 0 && (MouseX != LastMouseX || MouseY != LastMouseY);
		LastMouseX = MouseX;
		LastMouseY = MouseY;
	}
	In.hasMouse = LastMouseX >= 0;
	In.mouseX = FMath::Max(LastMouseX, 0.) / Width;
	In.mouseY = FMath::Max(LastMouseY, 0.) / Height;

	const bool bFocus = FApp::HasFocus();
	if (bHadFocus && !bFocus)
	{
		Game->pause(true);
	}
	bHadFocus = bFocus;

	if (DevPanel)
	{
		// Bare i testkjøringer: F1 åpner panelet
		DevPanel->tick(*Game, DeltaTime, In, WasInputKeyJustPressed(EKeys::F1));
		const std::string Log = DevPanel->takeLog();
		if (!Log.empty())
		{
			FFileHelper::SaveStringToFile(FString(UTF8_TO_TCHAR(Log.c_str())), *(FPaths::ProjectSavedDir() / TEXT("tower-dev.log")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
		}
	}
	else
	{
		Game->tick(DeltaTime, In);
	}
	if (StoreAgain > 0 && FPlatformTime::Seconds() > StoreAgain)
	{
		StoreAgain = 0;
		Game->saveDirty = true;
	}
	if (Game->saveDirty)
	{
		Store();
	}
	Upload(Picture, Game->R.VW, Game->R.VH, Game->R.FB.data());
	const tower::Renderer::Layer& Hero = Game->R.hero;
	if (Hero.w > 0)
	{
		// Fast størrelse, så teksturen ikke lages på nytt når figuren skifter ramme
		HeroPixels.assign(HeroSize * HeroSize, 0);
		for (int32 Y = 0; Y < FMath::Min(Hero.h, HeroSize); Y++)
		{
			for (int32 X = 0; X < FMath::Min(Hero.w, HeroSize); X++)
			{
				HeroPixels[Y * HeroSize + X] = Hero.px[Y * Hero.w + X];
			}
		}
		Upload(HeroPicture, HeroSize, HeroSize, HeroPixels.data());
	}
	Upload(Overlay, Game->U.W, Game->U.H, Game->U.px.data());
	if (Game->quit)
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
}

void ATowerController::Upload(TObjectPtr<UTexture2D>& Texture, int32 Width, int32 Height, const uint32* Pixels)
{
	if (!Texture || Texture->GetSizeX() != Width || Texture->GetSizeY() != Height)
	{
		Texture = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
		Texture->Filter = TF_Nearest;
		Texture->SRGB = true;
		Texture->NeverStream = true;
		Texture->UpdateResource();
	}
	// Tegnetråden leser bufferen senere, så hvert bilde får sin egen og frigjør den etterpå. Rødt og blått bytter plass.
	const int32 Count = Width * Height;
	uint32* Buffer = static_cast<uint32*>(FMemory::Malloc(Count * sizeof(uint32)));
	for (int32 i = 0; i < Count; i++)
	{
		const uint32 C = Pixels[i];
		Buffer[i] = (C & 0xff00ff00u) | (C & 0xffu) << 16 | (C >> 16 & 0xffu);
	}
	FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, Width, Height);
	Texture->UpdateTextureRegions(0, 1, Region, Width * sizeof(uint32), sizeof(uint32), reinterpret_cast<uint8*>(Buffer),
		[](uint8* Source, const FUpdateTextureRegion2D* Regions)
		{
			FMemory::Free(Source);
			delete Regions;
		});
}

// ---------------------------------------------------------------- visning
void ATowerHUD::DrawHUD()
{
	Super::DrawHUD();
	const ATowerController* Controller = Cast<ATowerController>(PlayerOwner);
	if (!Canvas || !Controller || !Controller->Game.IsValid())
	{
		return;
	}
	const tower::Game& Game = *Controller->Game;
	auto Draw = [this](const UTexture2D* Texture, int32 Scale, ESimpleElementBlendMode Blend, double X, double Y)
	{
		if (Texture && Texture->GetResource())
		{
			FCanvasTileItem Tile(FVector2D(FMath::RoundToDouble(X), FMath::RoundToDouble(Y)), Texture->GetResource(), FVector2D(Texture->GetSizeX() * Scale, Texture->GetSizeY() * Scale), FLinearColor::White);
			Tile.BlendMode = Blend;
			Canvas->DrawItem(Tile);
		}
	};
	// Bildet og helten flyttes hele skjermpiksler, ikke hele spillpiksler. Da ruller kameraet jevnt også på skrå.
	const int32 Scale = Game.scale();
	const tower::Renderer& R = Game.R;
	Draw(Controller->Picture, Scale, SE_BLEND_Opaque, -R.subX * Scale, -R.subY * Scale);
	if (R.hero.w > 0)
	{
		Draw(Controller->HeroPicture, Scale, SE_BLEND_Translucent, (R.hero.x + R.hero.dx - R.subX) * Scale, (R.hero.y + R.hero.dy - R.subY) * Scale);
	}
	Draw(Controller->Overlay, Game.uiScale(), SE_BLEND_Translucent, 0, 0);
}

ATowerGameMode::ATowerGameMode()
{
	PlayerControllerClass = ATowerController::StaticClass();
	HUDClass = ATowerHUD::StaticClass();
	DefaultPawnClass = nullptr;
}
