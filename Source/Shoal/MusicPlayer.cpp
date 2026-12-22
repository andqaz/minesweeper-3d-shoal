// Потоковые дорожки из /Game/Music. Изменения экрана и переходы между
// треками обрабатываются отдельно, чтобы повтор партии не прерывал музыку.
#include "MusicPlayer.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundWave.h"

namespace Shoal
{
namespace
{
constexpr float Crossfade = 3.f;
constexpr float Transition = 1.15f;
} // namespace
void MusicPlayer::Playlist::Shuffle(int last)
{
    for (int i = 2; i > 0; --i)
        Swap(order[i], order[FMath::RandRange(0, i)]);
    if (order[0] == last)
        Swap(order[0], order[FMath::RandRange(1, 2)]);
    cursor = 0;
}

void MusicPlayer::Next(AActor *owner, Playlist &list, float volume)
{
    if (list.cursor == 3)
        list.Shuffle(list.order[2]);
    const FString id = FString::Printf(TEXT("M%d%d"), active, list.order[list.cursor++]);
    auto *wave = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Music/%s.%s"), *id, *id));
    if (!wave || wave->GetDuration() <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Unavailable music resource %s"), *id);
        retry = 2.f;
        return;
    }
    const bool overlap = list.channel.IsValid() && list.channel->IsPlaying();
    if (overlap)
    {
        tail = list.channel;
        tail->FadeOut(Crossfade, 0.f, EAudioFaderCurve::Sin);
    }
    auto *audio = NewObject<UAudioComponent>(owner);
    audio->bAutoActivate = false;
    audio->bAutoDestroy = true;
    audio->bIsUISound = true;
    audio->bAllowSpatialization = false;
    audio->SetSound(wave);
    audio->RegisterComponent();
    audio->SetVolumeMultiplier(volume * list.level);
    list.channel = audio;
    list.remaining = wave->GetDuration();
    // Звук может закончиться раньше игрового таймера, например после сворачивания.
    // Старый канал при затухании не должен сбросить уже начавшийся трек.
    audio->OnAudioFinishedNative.AddWeakLambda(owner, [&list](UAudioComponent *finished) {
        if (list.channel.Get() == finished)
        {
            list.channel.Reset();
            list.remaining = 0;
        }
    });
    // В автоматическом прогоне трек начинается за несколько секунд до перехода.
    const bool test = FParse::Param(FCommandLine::Get(), TEXT("ShoalSettings")) ||
                      (active == Steppe && FParse::Param(FCommandLine::Get(), TEXT("ShoalSteppe")));
    float testWindow = test ? 6.f : 0.f;
#if !UE_BUILD_SHIPPING
    int32 checkGroup;
    if (FParse::Value(FCommandLine::Get(), TEXT("ShoalMusicCheck="), checkGroup))
        testWindow = 8.f;
#endif
    const float offset = testWindow > 0 ? FMath::Max(0.f, list.remaining - testWindow) : 0.f;
    list.remaining -= offset;
    // Третий трек теста завершается естественно, проверяя переход без таймера.
    if (testWindow > 0 && list.cursor == 3)
        list.remaining += 15.f;
#if !UE_BUILD_SHIPPING
    // Проверяем сигнал микшера, поскольку успешный вызов FadeIn не гарантирует звук.
    if (testWindow > 0)
        audio->OnAudioSingleEnvelopeValueNative.AddLambda(
            [id, reported = false](const UAudioComponent *, const USoundWave *, float amplitude) mutable {
                if (!reported && amplitude > .0001f)
                {
                    UE_LOG(LogTemp, Display, TEXT("Shoal music signal %s: %.6f"), *id, amplitude);
                    reported = true;
                }
            });
#endif
    audio->FadeIn(overlap ? Crossfade : .2f, 1.f, offset, EAudioFaderCurve::Sin);
    UE_LOG(LogTemp, Display, TEXT("Shoal music group %d, entry %d, overlap %d, asset %s"), active, list.cursor,
           int(overlap), *id);
}

void MusicPlayer::Update(AActor *owner, int group, float volume, float dt)
{
    if (active < 0)
        for (auto &list : lists)
            list.Shuffle(-1);
    if (group != active)
    {
        if (active == Menu && lists[Menu].channel.IsValid())
        {
            tail = lists[Menu].channel;
            if (volume == 0)
                tail->Stop();
            else
                tail->FadeOut(Transition, 0.f);
            lists[Menu].channel.Reset();
            lists[Menu].level = 0;
        }
        active = group;
        retry = 0;
        auto &list = lists[group];
        if (group == Menu && list.cursor)
            list.Shuffle(list.order[list.cursor - 1]);
        if (list.channel.IsValid())
            list.channel->SetPaused(false);
    }
    retry -= dt;
    if (tail.IsValid())
        tail->SetVolumeMultiplier(volume); // Учитываем изменение громкости во время перехода.
    for (int i = 0; i < int(UE_ARRAY_COUNT(lists)); ++i)
    {
        auto &list = lists[i];
        if (i != active && list.level <= 0)
            continue;
        list.level = FMath::Clamp(list.level + (i == active ? dt : -dt) / Transition, 0.f, 1.f);
        if (list.channel.IsValid())
        {
            if (list.level == 0 || volume == 0)
            {
                list.channel->SetPaused(true);
                continue;
            }
            if (list.channel->GetPlayState() == EAudioComponentPlayState::Paused)
                list.channel->SetPaused(false);
            list.channel->SetVolumeMultiplier(volume * list.level);
            if (list.channel->GetPlayState() == EAudioComponentPlayState::Stopped)
                list.channel.Reset();
            else
                list.remaining -= dt;
        }
        if (i == active && volume > 0 && retry <= 0 && (!list.channel.IsValid() || list.remaining <= Crossfade))
            Next(owner, list, volume);
    }
}
} // namespace Shoal
