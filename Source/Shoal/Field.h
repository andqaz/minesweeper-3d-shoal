// Общие правила для Unreal и WebAssembly. Поле хранится без динамических выделений памяти.
#pragma once
namespace Shoal
{
/// Состояние клетки. Число соседей доступно после первого открытия.
struct Cell
{
    bool mine, flag, open;
    int count;
    /// -1 исключает клетку из цепочки, ноль соответствует первой взорванной мине.
    int ignitionMs = -1;
};
/// Модель прямоугольного поля. Отрицательный результат означает поражение.
struct Field
{
    static constexpr int MaxWidth = 40, MaxHeight = 30, Capacity = MaxWidth * MaxHeight;
    int width = 0, height = 0, mines = 0, flags = 0, remaining = 0, result = 0, hit = -1;
    bool started = false;
    Cell cells[Capacity]{};
    /// Подтверждает флаг только после завершения партии, не выдавая мину во время игры.
    bool found(int index) const
    {
        return result != 0 && cells[index].flag && cells[index].mine;
    }
    /// Создаёт новое поле. Возвращает false для недопустимых размеров или плотности.
    bool reset(int w, int h, int bombs, unsigned seed);
    /// Возвращает true только при попытке добавить лишний флаг на закрытую клетку.
    bool flagLimit(int index) const
    {
        return !result && flags >= mines && index >= 0 && index < width * height && !cells[index].open &&
               !cells[index].flag;
    }
    /// Задержка до итогов в миллисекундах с учётом последнего подрыва.
    int resultDelay() const;
    /// Меняет флаг или открывает клетку по индексу. Возвращает признак изменения.
    bool play(int index, bool mark);

private:
    unsigned state = 1;
    int lastIgnitionMs = 0;
    void plant(int first);
    void schedule();
    template <class F> void nearby(int i, F visit)
    {
        for (int y = i / width - 1; y <= i / width + 1; ++y)
            for (int x = i % width - 1; x <= i % width + 1; ++x)
                if (x >= 0 && y >= 0 && x < width && y < height && y * width + x != i)
                    visit(y * width + x);
    }
};
} // namespace Shoal
