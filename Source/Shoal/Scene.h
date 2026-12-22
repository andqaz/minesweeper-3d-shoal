// Динамика окружения и эффектов. Получает события от контроллера и строит сетки сцены.
#pragma once
#include "Geometry.h"
#include "Field.h"
namespace Shoal
{
/// Материал закрытых клеток и способ раскрытия участка.
enum class Biome
{
    Sea,
    Meadow,
    Winter,
    Desert,
    Steppe
};
/// Событие на поверхности с временем начала и силой удара.
struct Impact
{
    FVector p;
    double time, power;
};
/// Общая система координат, анимаций плиток и возмущений.
struct Scene
{
    Field field;
    FRotator cameraRotation = FRotator::ZeroRotator;
    /// Добавляет развевающийся флажок в точке p.
    void flag(Mesh &m, Mesh &cloth, int index) const;
    double marked[Field::Capacity]{};
    /// Время с начала движения бочки. Отрицательное значение означает, что груз стоит на палубе.
    double cargoAge(int index) const;
    /// Положение груза в полёте, на воде и при погружении.
    FVector cargoPosition(int index, double age, double &afloat) const;
    /// Выбрасывает щепки и создаёт всплески в точках падения бочек.
    void pierEffects(Mesh &fx) const;
    /// Возвращает true только после срабатывания этой клетки в цепочке.
    bool revealedMine(int i) const
    {
        return field.result < 0 && field.cells[i].ignitionMs >= 0 &&
               time - blast >= field.cells[i].ignitionMs * .001;
    }
    Biome biome = Biome::Sea;
    bool lightweight = PLATFORM_IOS || PLATFORM_ANDROID;
    double time = 0, opened[Field::Capacity]{}, blast = -10;
    double flagWarning = -10, resultsAt = -1;
    bool personalBest = false, finalePlayed = false;
    double finaleAt = -10;
    /// Карточка остаётся скрытой при осмотре поля, пока игрок не вызовет её повторно.
    bool showingResults() const
    {
        return field.result && resultsAt >= 0 && time >= resultsAt;
    }
    int hover = -1;
    TArray<Impact> waves;
    double lastBlast = -10;
    /// Возвращает новую вспышку по времени, обновляет импульсы на поверхности.
    int nextBlast();
    /// Добавляет облако от отдельной мины в общий буфер дыма.
    void plume(Mesh &smoke, FVector origin, double age, double scale, int count, int seed) const;
    /// Возвращает центр клетки в сантиметрах.
    FVector center(int i) const;
    /// Суммирует затухающие волны для данной точки.
    double wave(FVector p) const;
    /// Рисует воду или траву в пределах видимой области.
    void landscape(Mesh &mesh, double span, double depth);
    /// Распределяет пучки травы и цветы вокруг клеток.
    void meadowSurface(Mesh &mesh, double w, double h);
    /// Открывает камень под движущейся кромкой песка.
    void steppeTile(Mesh &mesh, int index, double progress) const;
    /// Строит только рельеф, плиты и неподвижную разметку.
    void tiles(Mesh &mesh, Mesh &frame);
    /// Добавляет динамические метки поверх сохранённой поверхности.
    void markers(Mesh &frame, Mesh &cloth) const;
    /// Доля расчищенной поверхности с учётом задержки цепочки ходов.
    double progress(int i) const;
    /// Рисует баллистические частицы и фронты ударных волн.
    void particles(Mesh &mesh, Mesh &smoke);
    /// Обновляет вращение и столкновения фрагментов взорванной мины.
    void fragments(Mesh &mesh, double age, FVector origin);
};
/// Снимок именно загруженных секций, независимый от сохранения партии на время обучения.
struct TerrainState
{
    /// Сравнивает геометрию с предыдущим кадром и запоминает новое состояние.
    bool changed(const Scene &scene);

private:
    int width = 0, height = 0;
    Biome biome = Biome::Sea;
    bool lightweight = false;
    double reveal[Field::Capacity]{};
    uint8 pattern[Field::Capacity]{};
};
} // namespace Shoal
