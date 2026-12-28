// Жизненный цикл сцены Unreal, кадрирование и передача игровых событий эффектам.
#include "ShoalMode.h"
#include "Diorama.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Components/AudioComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Guid.h"
#include "Sound/SoundWave.h"
AShoalMode::AShoalMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = AShoalHUD::StaticClass();
}
void AShoalHUD::BeginPlay()
{
    Super::BeginPlay();
    PlayerOwner->bShowMouseCursor = true;
    PlayerOwner->bAutoManageActiveCameraTarget = false;
    View = GetWorld()->SpawnActor<ACameraActor>();
    Surroundings = NewObject<UShoalDiorama>(this);
    View->GetCameraComponent()->bConstrainAspectRatio = false;
    View->GetCameraComponent()->SetFieldOfView(39);
    View->GetCameraComponent()->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    PlayerOwner->SetViewTarget(View);
    auto *Sun = GetWorld()->SpawnActor<ADirectionalLight>();
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->SetActorRotation(FRotator(-42, 44, 0));
    Sun->GetLightComponent()->SetIntensity(4);
    Sun->GetLightComponent()->SetLightColor(FLinearColor(1, .86f, .66f));
    Flash = NewObject<UPointLightComponent>(View);
    Flash->RegisterComponent();
    Flash->SetAttenuationRadius(1250);
    Flash->SetLightColor(FLinearColor(1, .34f, .075f));
    Flash->SetIntensity(0);
    auto make = [&](const TCHAR *path) {
        auto *component = NewObject<UProceduralMeshComponent>(View);
        component->RegisterComponent();
        component->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, path));
        component->SetCastShadow(!Scene.lightweight);
        return component;
    };
    Board = make(TEXT("/Game/M_panel.M_panel"));
    Ground = make(TEXT("/Game/M_ocean.M_ocean"));
    GridSurface = make(TEXT("/Game/M_Shoal.M_Shoal"));
    GridSurface->SetCastShadow(false);
    Fx = make(TEXT("/Game/M_Shoal.M_Shoal"));
    Smoke = make(TEXT("/Game/M_plume.M_plume"));
    Cloth = make(TEXT("/Game/M_cloth.M_cloth"));
    Cloth->SetCastShadow(false);
    Smoke->SetCastShadow(false);
    Fx->SetCastShadow(false);
    Smoke->SetTranslucentSortPriority(4);
    Ground->SetCastShadow(false);
    for (const TCHAR *name :
         {TEXT("Surf"), TEXT("Wind"), TEXT("Latch"), TEXT("Pin"), TEXT("Blast"), TEXT("Hoist"), TEXT("Fold"),
          TEXT("Splash"), TEXT("Sand"), TEXT("Powder"), TEXT("Salute"), TEXT("Best"), TEXT("Defeat")})
    {
        const FString path = FString::Printf(TEXT("/Game/Sounds/%s.%s"), name, name);
        Sounds.Add(LoadObject<USoundWave>(nullptr, *path));
    }
    auto &post = View->GetCameraComponent()->PostProcessSettings;
    post.bOverride_AutoExposureMethod = true;
    post.AutoExposureMethod = AEM_Manual;
    post.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    post.AutoExposureApplyPhysicalCameraExposure = false;
    post.bOverride_AutoExposureBias = true;
    post.AutoExposureBias = 0.f;
    post.bOverride_VignetteIntensity = true;
    post.VignetteIntensity = .58f;
    post.bOverride_BloomIntensity = true;
    post.BloomIntensity = .62f;
    post.bOverride_BloomThreshold = true;
    post.BloomThreshold = 1.28f;
    post.bOverride_ScreenSpaceReflectionIntensity = true;
    post.ScreenSpaceReflectionIntensity = 58.f;
    post.bOverride_ScreenSpaceReflectionMaxRoughness = true;
    post.ScreenSpaceReflectionMaxRoughness = .36f;
    Profile = UShoalVoyage::Open(this);
    if (Profile->AutoGraphics && Profile->DetectGraphics())
        Saved = Profile->Store();
    if (!FParse::Param(FCommandLine::Get(), TEXT("ShoalSmoke")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("ShoalTour")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("ShoalMines")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("ShoalWind")))
    {
        Columns = Profile->Columns;
        Rows = Profile->Rows;
        Bombs = Profile->Bombs;
        Scene.biome = static_cast<Shoal::Biome>(Profile->ThemeIndex);
    }
    FirstLanguage = !Languages.Load(Profile->Language);
    GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version,
                       GGameIni);
    Profile->Apply();
    Scene.lightweight = Profile->Detail < 2;
    Restart();
    if (!FParse::Param(FCommandLine::Get(), TEXT("ShoalSmoke")))
    {
        Page = FirstLanguage ? Screen::Language : Screen::Home;
        HasMatch = false;
        for (const TCHAR *test : {TEXT("ShoalSettings"), TEXT("ShoalTour"), TEXT("ShoalWind"), TEXT("ShoalMines"),
                                  TEXT("ShoalLesson")})
            if (FParse::Param(FCommandLine::Get(), test))
                Page = Screen::Home;
    }
}
void AShoalHUD::Restart()
{
    // На Windows Rand() возвращает только 15 бит. Берём полное 32-битное слово
    // независимо от генератора, которым пользуются анимации и музыка.
    if (!Scene.field.reset(Columns, Rows, Bombs, FGuid::NewGuid().A))
        return;
    for (auto &value : Scene.opened)
        value = -1;
    for (auto &stamp : Scene.marked)
        stamp = -10;
    Scene.waves.Reset();
    Scene.blast = FlashAt = SoundAt = -10;
    Scene.lastBlast = 0;
    Scene.resultsAt = -1;
    Scene.personalBest = Scene.finalePlayed = false;
    Scene.finaleAt = -10;
    Scene.flagWarning = -10;
    Elapsed = 0;
    Page = Screen::Play;
    HasMatch = true;
    FlagMode = false;
    Orbit.reset();
    LastFrame = -1;
}
void AShoalHUD::Action(int index, bool mark)
{
    auto &f = Scene.field;
    if (mark && f.flagLimit(index))
        Scene.flagWarning = Scene.time;
    if (!f.play(index, mark))
        return;
    Scene.flagWarning = -10;
    if (!BeforeLesson && f.result)
        Scene.resultsAt = Scene.time + f.resultDelay() * .001;
    if (!BeforeLesson && f.result > 0 && !FParse::Param(FCommandLine::Get(), TEXT("ShoalWind")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("ShoalMines")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("ShoalTour")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("ShoalSmoke")))
    {
        const FString layout = UShoalVoyage::Key(f.width, f.height, f.mines);
        if (FParse::Param(FCommandLine::Get(), TEXT("ShoalResults")))
        {
            auto *testProfile = NewObject<UShoalVoyage>(this);
            Scene.personalBest = testProfile->Win(layout, Elapsed);
        }
        else
        {
            Scene.personalBest = Profile->Win(layout, Elapsed);
            Saved = Profile->Store();
        }
    }
    if (mark)
        Scene.marked[index] = Scene.time;
    bool boom = f.result < 0;
    FVector origin = Scene.center(boom ? f.hit : index);
    Scene.waves.Add({origin, Scene.time, boom ? 75. : mark ? 4. : 17.});
    if (boom)
    {
        Scene.blast = FlashAt = SoundAt = Scene.time;
        Flash->SetWorldLocation(origin + FVector(0, 0, 235));
    }
    for (int i = 0; i < f.width * f.height; i++)
    {
        if (!f.cells[i].open && !f.found(i))
            Scene.opened[i] = -1;
        else if (Scene.opened[i] < 0)
            Scene.opened[i] = Scene.time + FVector::Dist2D(origin, Scene.center(i)) * .00051;
    }
    int cue = boom   ? 4
              : mark ? (f.cells[index].flag ? 5 : 6)
              : (Scene.biome == Shoal::Biome::Desert || Scene.biome == Shoal::Biome::Steppe) ? 8
              : Scene.biome == Shoal::Biome::Winter                                          ? 9
                                                                                             : 2;
    if (auto *sound = Sounds[cue].Get())
        UGameplayStatics::PlaySound2D(this, sound, (boom ? .88f : .76f) * Profile->EffectsVolume * .01f,
                                      boom ? 1.f : FMath::FRandRange(.92f, 1.09f));
}
void AShoalHUD::Frame()
{
    auto &f = Scene.field;
    double span = FMath::Max(f.width * 149., f.height * 169. * W / H);
    double age = Scene.time - Scene.blast;
    if (!HasMatch && Page == Screen::Home)
        Orbit.targetYaw = 6 * sin(Scene.time * .19);
    Camera(span, age);
    int next = Scene.nextBlast();
    if (next >= 0)
    {
        FlashAt = Scene.time;
        Flash->SetWorldLocation(Scene.center(next) + FVector(0, 0, 174));
        if (Scene.time - SoundAt > .105)
        {
            SoundAt = Scene.time;
            float crescendo = FMath::Min(1., age / 4.);
            UGameplayStatics::PlaySound2D(this, Sounds[4],
                                          (.11f + .14f * crescendo) * Profile->EffectsVolume * .01f,
                                          1.65f - .4f * crescendo);
        }
    }
    double flashAge = Scene.time - FlashAt;
    Flash->SetIntensity(flashAge < 1 ? (age < .95 ? 490000 : 143000) * exp(-10 * flashAge) : 0);
    if (LastFrame >= 0 && Scene.time - LastFrame < (Scene.lightweight ? .032 : .015))
        return;
    LastFrame = Scene.time;
    Scene.waves.RemoveAll([&](auto &e) { return Scene.time - e.time > 2.5; });
    if (!LoadedBiome.IsSet() || LoadedBiome.GetValue() != Scene.biome)
    {
        if (Ambience)
            Ambience->FadeOut(.7f, 0.f);
        LoadedBiome = Scene.biome;
        auto &lighting = View->GetCameraComponent()->PostProcessSettings;
        const bool steppeLighting = Scene.biome == Shoal::Biome::Steppe;
        lighting.VignetteIntensity = steppeLighting ? .13f : .58f;
        lighting.AutoExposureBias = steppeLighting ? .24f : 0.f;
        bool dry = Scene.biome != Shoal::Biome::Sea;
        Ground->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, dry ? TEXT("/Game/M_Shoal.M_Shoal")
                                                                           : TEXT("/Game/M_ocean.M_ocean")));
        Ambience = UGameplayStatics::SpawnSound2D(this, Sounds[dry ? 1 : 0], 1.f);
        if (Ambience)
        {
            Ambience->SetVolumeMultiplier(Profile->EnvironmentVolume * .01f);
            Ambience->SetPitchMultiplier(Scene.biome == Shoal::Biome::Winter ? .66f : 1.f);
            Ambience->FadeIn(1.25f, .64f);
        }
    }
    Surroundings->Update(View, Scene);
    if (Scene.biome == Shoal::Biome::Sea && Scene.time - LastSplash > .19)
    {
        for (int i = 0; i < f.width * f.height; i++)
        {
            double ageCargo = Scene.cargoAge(i);
            if (ageCargo < 0 || ageCargo > 2.2)
                continue;
            double waterTime;
            Scene.cargoPosition(i, ageCargo, waterTime);
            if (waterTime < 0 || waterTime > .09)
                continue;
            UGameplayStatics::PlaySound2D(this, Sounds[7], .0044f * Profile->EffectsVolume,
                                          FMath::FRandRange(.84f, 1.15f));
            LastSplash = Scene.time;
            break;
        }
    }
    if (DrawnTerrain.changed(Scene))
    {
        Shoal::Mesh tiles, grid;
        Scene.tiles(tiles, grid);
        tiles.submit(Board);
        grid.submit(GridSurface);
    }
    auto &fx = EffectBuffer;
    auto &smoke = SmokeBuffer;
    auto &flags = FlagBuffer;
    fx.reset();
    smoke.reset();
    flags.reset();
    Scene.markers(fx, flags);
    // Сетка воды принадлежит HUD и остаётся на месте даже при временной смене Scene.
    const FIntVector gridKey(f.width, f.height, Scene.lightweight ? 1 : 2);
    if (Scene.biome != Shoal::Biome::Sea || WaterGrid != gridKey)
        LandscapeBuffer.reset();
    WaterGrid = Scene.biome == Shoal::Biome::Sea ? gridKey : FIntVector::ZeroValue;
    flags.submit(Cloth);
    Scene.landscape(LandscapeBuffer, span, span * H / W);
    Scene.particles(fx, smoke);
    Surroundings->AppendShards(fx, Scene);
    smoke.submit(Smoke);
    LandscapeBuffer.submit(Ground);
    fx.submit(Fx);
    if (FParse::Param(FCommandLine::Get(), TEXT("ShoalSmoke")))
    {
        if (Scene.time > 1.4 && Scene.time < 1.5)
            FScreenshotRequest::RequestScreenshot(TEXT("Start.png"), false, false);
        if (Scene.time > 2.26 && Scene.time < 2.34)
            FScreenshotRequest::RequestScreenshot(TEXT("Ripple.png"), false, false);
        if (Scene.time > 2 && !f.started)
            Action(40, false);
        if (Scene.time > 4 && Scene.biome == Shoal::Biome::Sea)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("Water.png"), false, false);
            Scene.biome = Shoal::Biome::Meadow;
        }
        if (Scene.time > 5.7 && Scene.time < 5.8)
            FScreenshotRequest::RequestScreenshot(TEXT("Grass.png"), false, false);
        if (Scene.time > 6 && Scene.biome == Shoal::Biome::Meadow)
            Scene.biome = Shoal::Biome::Winter;
        if (Scene.time > 7 && Scene.time < 7.15)
            FScreenshotRequest::RequestScreenshot(TEXT("Winter.png"), false, false);
        if (Scene.time > 7.25 && Scene.biome == Shoal::Biome::Winter)
        {
            Scene.biome = Shoal::Biome::Desert;
            Restart();
            Action(40, false);
        }
        if (Scene.time > 7.6 && Scene.time < 7.71)
            FScreenshotRequest::RequestScreenshot(TEXT("Clearing.png"), false, false);
        if (Scene.time > 8.25 && Scene.time < 8.43)
            FScreenshotRequest::RequestScreenshot(TEXT("Egypt.png"), false, false);
        if (Scene.time > 8.6 && !f.result)
        {
            for (int i = 0; i < 81; i++)
                if (f.cells[(i + 31) % 81].mine)
                {
                    Action((i + 31) % 81, false);
                    break;
                }
        }
        if (age > .66 && age < .73)
            FScreenshotRequest::RequestScreenshot(TEXT("Smoke.png"), false, false);
        if (age > .19 && age < .27)
            FScreenshotRequest::RequestScreenshot(TEXT("Blast.png"), false, false);
        if (age > 2.14 && age < 2.23)
            FScreenshotRequest::RequestScreenshot(TEXT("Chain.png"), false, false);
        if (age > 5.26 && age < 5.4)
            FScreenshotRequest::RequestScreenshot(TEXT("After.png"), false, false);
        if (Scene.time > 14.5)
            FPlatformMisc::RequestExit(false);
    }
}
void AShoalHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!View || !Canvas || !Canvas->SizeY)
        return;
    // Контроллер завершает настройку локального ввода после BeginPlay HUD.
    if (Scene.time == 0)
        PlayerOwner->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    W = Canvas->SizeX;
    H = Canvas->SizeY;
    Scale = FMath::Min(W / 600, H / ((Page == Screen::Home && W <= H * 1.56) ? 680 : 620));
    double dt = GetWorld()->GetDeltaSeconds();
    const bool gallery = FParse::Param(FCommandLine::Get(), TEXT("ShoalGallery")) ||
                         FParse::Param(FCommandLine::Get(), TEXT("ShoalSteppe"));
    if (gallery && GalleryStart >= 0 && TourStep % Languages.Codes.Num() != 0 &&
        !FParse::Param(FCommandLine::Get(), TEXT("ShoalSteppe")))
        dt = 0;
    Scene.time += dt;
#if !UE_BUILD_SHIPPING
    // Изолированный прогон одной очереди без окружения, меню и записи профиля.
    static const int32 musicCheck = [] {
        int32 group = -1;
        FParse::Value(FCommandLine::Get(), TEXT("ShoalMusicCheck="), group);
        return group;
    }();
    if (musicCheck >= 0 && musicCheck <= Shoal::MusicPlayer::Steppe)
    {
        const bool muted = Scene.time >= 1 && Scene.time < 2;
        const bool inMenu = Scene.time >= 3 && Scene.time < 5;
        Music.Update(this, inMenu ? Shoal::MusicPlayer::Menu : musicCheck, muted ? 0.f : .5f, dt);
        if (Scene.time >= 26)
            FPlatformMisc::RequestExit(false);
        return;
    }
#endif
    if (!BeforeLesson && Scene.field.started && !Scene.field.result && Page == Screen::Play)
        Elapsed += dt;
    const int music = Scene.biome == Shoal::Biome::Steppe ? Shoal::MusicPlayer::Steppe : int(Scene.biome);
    Music.Update(this, Page == Screen::Play ? music : Shoal::MusicPlayer::Menu, Profile->MusicVolume * .01f, dt);
    Frame();
    if (FParse::Param(FCommandLine::Get(), TEXT("ShoalWind")))
        WindTour();
    else if (FParse::Param(FCommandLine::Get(), TEXT("ShoalMines")))
        MineTour();
    else if (FParse::Param(FCommandLine::Get(), TEXT("ShoalTour")))
        Tour();
    if (gallery)
        GalleryFrame();
    else if (FParse::Param(FCommandLine::Get(), TEXT("ShoalResults")))
        MatchTour();
    else if (FParse::Param(FCommandLine::Get(), TEXT("ShoalLocales")))
        LocaleTour();
    else if (FParse::Param(FCommandLine::Get(), TEXT("ShoalSettings")))
        SettingsTour();
    else if (FParse::Param(FCommandLine::Get(), TEXT("ShoalLesson")))
        LessonTour();
    else
        Input(dt);
    if (FinaleSound && (Page != Screen::Play || !Scene.showingResults()))
    {
        if (IsValid(FinaleSound))
            FinaleSound->FadeOut(.14f, 0.f);
        FinaleSound = nullptr;
    }
    if (!gallery)
        SavePreferences();
}
