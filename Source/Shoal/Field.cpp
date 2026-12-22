// Расстановка мин и итеративное раскрытие областей для обеих версий игры.
#include "Field.h"
namespace Shoal
{
bool Field::reset(int w, int h, int bombs, unsigned seed)
{
    if (w < 5 || w > MaxWidth || h < 5 || h > MaxHeight || bombs < 1 || bombs > w * h - 9)
        return false;
    width = w;
    height = h;
    mines = bombs;
    remaining = w * h - bombs;
    flags = result = 0;
    started = false;
    hit = -1;
    state = seed ? seed : 1;
    for (int i = 0; i < w * h; i++)
        cells[i] = {};
    return true;
}
void Field::plant(int first)
{
    int choices[Capacity], size = 0;
    for (int i = 0; i < width * height; i++)
    {
        int dx = i % width - first % width, dy = i / width - first / width;
        if (dx * dx > 1 || dy * dy > 1)
            choices[size++] = i;
    }
    for (int n = 0; n < mines; n++)
    {
        // Xorshift32 обходит ненулевые значения. Отбрасываем неполный
        // последний блок, чтобы у всех оставшихся клеток было поровну остатков.
        const unsigned limit = ~0u - (~0u % size);
        do
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
        } while (state > limit);
        int k = state % size, i = choices[k];
        choices[k] = choices[--size];
        cells[i].mine = true;
        nearby(i, [&](int j) { cells[j].count++; });
    }
    started = true;
}
void Field::schedule()
{
    // Двигаемся от точки подрыва наружу. На плотных полях вся цепочка занимает до девяти секунд.
    auto distance = [&](int i) {
        int dx = i % width - hit % width, dy = i / width - hit / width;
        return dx * dx + dy * dy;
    };
    cells[hit].ignitionMs = 0;
    // Стабильная сортировка подсчётом сохраняет очередность равноудалённых мин.
    constexpr int maxDistance = (MaxWidth - 1) * (MaxWidth - 1) + (MaxHeight - 1) * (MaxHeight - 1);
    int order[Capacity], offsets[maxDistance + 1];
    const int limit = (width - 1) * (width - 1) + (height - 1) * (height - 1);
    for (int d = 0; d <= limit; ++d)
        offsets[d] = 0;
    auto explodes = [&](int i) { return i != hit && cells[i].mine && !cells[i].flag; };
    for (int i = 0; i < width * height; i++)
        if (explodes(i))
            ++offsets[distance(i)];
    int size = 0;
    for (int d = 0; d <= limit; ++d)
    {
        const int count = offsets[d];
        offsets[d] = size;
        size += count;
    }
    for (int i = 0; i < width * height; ++i)
        if (explodes(i))
            order[offsets[distance(i)]++] = i;
    int duration = size > 30 ? 7950 : size * 265;
    for (int j = 0; j < size; j++)
    {
        double u = size > 1 ? double(j) / (size - 1) : 0.;
        cells[order[j]].ignitionMs = 970 + int(duration * u * (1.64 - .64 * u));
    }
}
int Field::resultDelay() const
{
    if (result >= 0)
        return result ? 650 : 0;
    int last = 0;
    for (int i = 0; i < width * height; ++i)
        if (cells[i].ignitionMs > last)
            last = cells[i].ignitionMs;
    return last + 1150;
}
bool Field::play(int index, bool mark)
{
    if (index < 0 || index >= width * height || result)
        return false;
    Cell &c = cells[index];
    if (mark)
    {
        if (c.open || flagLimit(index))
            return false;
        c.flag = !c.flag;
        flags += c.flag ? 1 : -1;
        return true;
    }
    if (c.flag)
        return false;
    if (!started)
        plant(index);
    int queue[Capacity], tail = 0;
    auto reveal = [&](int i) {
        Cell &a = cells[i];
        if (a.open || a.flag || result)
            return;
        if (a.mine)
        {
            hit = i;
            schedule();
            result = -1;
            return;
        }
        a.open = true;
        --remaining;
        queue[tail++] = i;
    };
    if (c.open)
    {
        int around = 0;
        nearby(index, [&](int j) { around += cells[j].flag; });
        if (around == c.count)
            nearby(index, reveal);
    }
    else
        reveal(index);
    for (int k = 0; k < tail; k++)
        if (!cells[queue[k]].count)
            nearby(queue[k], reveal);
    if (!remaining && !result)
        result = 1;
    return tail || result;
}
} // namespace Shoal
