// Состояние музыкальной сессии Shoal. HUD передаёт номер мира и громкость,
// проигрыватель сохраняет позиции пяти карт и обновляет очередь меню.
#pragma once
#include "CoreMinimal.h"
class UAudioComponent;
class AActor;

namespace Shoal
{
/// Управляет зарегистрированными на владельце звуковыми компонентами Unreal.
class MusicPlayer
{
public:
    static constexpr int Menu = 4;
    static constexpr int Steppe = 5;
    /// Обновляет переходы за dt секунд. Индексы 0–3 соответствуют первым мирам, 4 — меню, 5 — степи.
    void Update(AActor *owner, int group, float volume, float dt);

private:
    struct Playlist
    {
        int order[3] = {0, 1, 2};
        int cursor = 0;
        float remaining = 0;
        float level = 0;
        TWeakObjectPtr<UAudioComponent> channel;
        void Shuffle(int last);
    };
    Playlist lists[Steppe + 1];
    int active = -1;
    float retry = 0;
    TWeakObjectPtr<UAudioComponent> tail;
    void Next(AActor *owner, Playlist &list, float volume);
};
} // namespace Shoal
