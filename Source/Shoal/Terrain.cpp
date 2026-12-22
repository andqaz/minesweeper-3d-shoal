// Сетка и слои грунта. Координаты текстуры непрерывны между участками одного биома.
#include "Scene.h"
namespace Shoal
{
namespace
{
void patch(Mesh &m, FVector p, double w, double h, FColor color)
{
    FVector x(h, 0, 0), y(0, w, 0);
    m.quad(p + x + y, p + x - y, p - x - y, p - x + y, color);
}
// Общие вершины соседних треугольников сохраняют мягкое освещение гребня.
void mound(Mesh &m, FVector p, double u, int index, bool numbered, int steps)
{
    const int start = m.points.Num(), stride = steps + 1;
    const double phase = index * 2.4;
    const FColor layer(numbered ? 255 : 0, 0, uint8(255 * u), 30);
    for (int row = 0; row <= steps; ++row)
    {
        double y = double(row) / steps - .5;
        double ridge = .06 + .085 * sin(5 * y + phase);
        for (int col = 0; col <= steps; ++col)
        {
            double x = double(col) / steps - .5;
            double slope = 1 - abs(x - ridge) / (x > ridge ? .5 - ridge : .5 + ridge);
            double front = FMath::SmoothStep(-.04, .32, x + .69 - 1.38 * u);
            double height = (29 + 4 * sin(phase)) * slope * (1 - 4 * y * y) * front;
            int v = m.points.Add(p + FVector(y * 100, x * 100, -3 + (8 + height) * front));
            m.colors.Add(layer);
            m.normals.Add(FVector::ZeroVector);
            if (!row || !col)
                continue;
            int a = v - 1, b = v - stride - 1, c = v - stride;
            m.indices.Append({v, a, b, v, b, c});
            FVector n = (m.points[b] - m.points[v]) ^ (m.points[a] - m.points[c]);
            for (int k : {v, a, b, c})
                m.normals[k] += n;
        }
    }
    for (int i = start; i < m.points.Num(); ++i)
        m.normals[i].Normalize();
}
// Кольца обвала привязаны к углам квадрата. Внешний контур стыкуется с соседними клетками.
void crater(Mesh &mesh, FVector p, int index, double base)
{
    const FColor tint = ink(0xffffff, 84);
    constexpr int count = 16;
    auto point = [&](int k, int ring) {
        double a = 2 * PI * (k % count) / count;
        double x = cos(a), y = sin(a);
        double jitter = sin(k % count * 17.3 + index * 31.);
        double r = ring == 0 ? 15 + 2 * jitter : ring == 1 ? 36 + 3 * jitter : 50 / FMath::Max(abs(x), abs(y));
        double z = ring == 0 ? -11 + 2 * jitter : ring == 1 ? 9 + 4 * jitter : base;
        return p + FVector(x * r, y * r, z);
    };
    for (int k = 0; k < count; ++k)
    {
        mesh.tri(p - FVector(0, 0, 15), point(k + 1, 0), point(k, 0), tint);
        for (int j = 0; j < 2; ++j)
            mesh.quad(point(k, j), point(k + 1, j), point(k + 1, j + 1), point(k, j + 1), tint);
    }
}
void rail(Mesh &m, FVector p, double w, double h, bool outside)
{
    patch(m, p, w, h, ink(0x050c12, 3));
    double trim = outside ? 2.4 : 1.2;
    patch(m, p + FVector(0, 0, 1), w - trim, h - trim, ink(outside ? 0xb38442 : 0x966833, 9));
    if (outside)
        patch(m, p + FVector(0, 0, 2), w - 4.5, h - 4.5, ink(0x22160c, 12));
}
} // namespace
double Scene::progress(int i) const
{
    if (!field.cells[i].open && !field.found(i))
        return 0;
    double t =
        FMath::Clamp((time - opened[i]) / (biome == Biome::Desert || biome == Biome::Steppe ? .84 : .44), 0., 1.);
    return t * t * (3 - 2 * t);
}
bool TerrainState::changed(const Scene &scene)
{
    const auto &f = scene.field;
    bool dirty =
        width != f.width || height != f.height || biome != scene.biome || lightweight != scene.lightweight;
    width = f.width;
    height = f.height;
    biome = scene.biome;
    lightweight = scene.lightweight;
    for (int i = 0; i < width * height; ++i)
    {
        const auto &cell = f.cells[i];
        // Учитываем отложенное раскрытие и взрывы, даже когда новых кликов нет.
        const double u = scene.revealedMine(i) ? -1. : scene.progress(i);
        const uint8 kind = (cell.mine ? 2 : 0) | (cell.count ? 1 : 0);
        dirty |= u != reveal[i] || kind != pattern[i];
        reveal[i] = u;
        pattern[i] = kind;
    }
    return dirty;
}

void Scene::markers(Mesh &frame, Mesh &cloth) const
{
    for (int i = 0; i < field.width * field.height; ++i)
    {
        const auto &c = field.cells[i];
        if (i == hover && !field.result)
        {
            const FVector p = center(i);
            const double outline = biome == Biome::Sea ? 6. : 16.;
            for (double sign : {-1., 1.})
            {
                patch(frame, p + FVector(sign * 44, 0, outline), 46, 2, ink(0xffa336, 122));
                patch(frame, p + FVector(0, sign * 44, outline), 2, 46, ink(0xffa336, 122));
            }
        }
        if (field.result ? field.found(i) : (c.flag || time - marked[i] < .48))
            flag(frame, cloth, i);
    }
}

void Scene::tiles(Mesh &mesh, Mesh &frame)
{
    const double w = field.width * 50., h = field.height * 50.;

    for (int i = 0; i < field.width * field.height; i++)
    {
        FVector p = center(i);
        auto &c = field.cells[i];
        double u = progress(i);
        if (revealedMine(i))
            crater(mesh, p, i, biome == Biome::Sea ? 4. : -4.);
        else if (biome == Biome::Steppe)
            steppeTile(frame, i, u);
        else if (biome == Biome::Sea)
            patch(mesh, p + FVector(0, 0, 4), 50, 50, ink(0xffffff, 65));
        else
        {
            patch(mesh, p - FVector(0, 0, 4), 50, 50,
                  ink(c.count ? 0xffffff : 0x00ffff, biome == Biome::Desert   ? 105
                                                     : biome == Biome::Winter ? 152
                                                                              : 140));
            if (biome == Biome::Winter && u < 1)
            {
                FColor layer(0, 0, uint8(255 * u), 210);
                patch(mesh, p + FVector(0, 0, 6 - 9 * u), 50, 50, layer);
            }
        }
    }
    // Сначала идут все плиты, затем насыпи. При том же числе насыпей индексы секции остаются прежними.
    if (biome == Biome::Desert)
    {
        const int steps = lightweight || field.width * field.height > 480 ? 6 : 10;
        for (int i = 0; i < field.width * field.height; ++i)
        {
            double u = revealedMine(i) ? 1. : progress(i);
            if (u < 1)
                mound(mesh, center(i), u, i, field.cells[i].count != 0, steps);
        }
    }
    for (FVector v : mesh.points)
        mesh.uv.Add(FVector2D(v.Y + w, v.X + h) / 100.);
    for (int x = 0; x <= field.width; x++)
    {
        bool edge = x == 0 || x == field.width;
        rail(frame, {0, x * 100 - w, 12}, edge ? 7. : 2.25, h + 7, edge);
    }
    for (int y = 0; y <= field.height; y++)
    {
        bool edge = y == 0 || y == field.height;
        rail(frame, {y * 100 - h, 0, 12.25}, w + 7, edge ? 7. : 2.25, edge);
        for (int x = 0; x <= field.width; x++)
        {
            FVector p(y * 100 - h, x * 100 - w, 15);
            bool outer = edge || x == 0 || x == field.width;
            patch(frame, p, outer ? 7 : 3.7, outer ? 7 : 3.7, ink(0x1a1009, 6));
            patch(frame, p + FVector(0, 0, 1), outer ? 4 : 2, outer ? 4 : 2, ink(0xe9af56, 23));
        }
    }
}
} // namespace Shoal
