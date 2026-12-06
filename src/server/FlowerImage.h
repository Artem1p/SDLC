#pragma once

#include <QImage>
#include <QString>

// Картинки из фото флориста.
// Цветок для букета: фон убирается, цветок ставится в полный рост на прозрачный холст 480×780
// (160×260 единиц), верхушкой у отметки 20 единиц. Квадратное фото бутона — для списка в «Собери сам».
namespace fb {

inline constexpr int kSpriteWidth = 480;
inline constexpr int kSpriteHeight = 780;
inline constexpr int kThumbSize = 480;
inline constexpr int kPhotoSide = 1600;       // длинная сторона фото букета
inline constexpr int kDefaultTolerance = 18;  // насколько цвет точки может отличаться от фона

struct FlowerPictures {
    QImage sprite;   // вырезанный цветок на прозрачном фоне; пустая картинка — фото не подошло
    QImage thumb;    // квадрат kThumbSize с бутоном, как на исходном фото
};

// Фон любого ровного цвета: его оттенок и плавные перепады света находятся по краям кадра,
// тени на фоне тоже считаются фоном. tolerance 6…45: больше — фон убирается смелее.
// error — почему фото не подошло (пустая строка — всё хорошо).
FlowerPictures makeFlowerPictures(const QImage& photo, bool removeBackground, int tolerance, QString* error);

// Только вырезанный цветок (см. makeFlowerPictures)
QImage makeFlowerSprite(const QImage& photo, bool removeBackground, QString* error);

// Фото букета для каталога: не больше kPhotoSide по длинной стороне. Пустая картинка — фото не подошло.
QImage makeProductPhoto(const QImage& photo, QString* error);

// Цвет бутона «#rrggbb»: средний цвет верхней части цветка без зелени (для зелени — средний цвет веток).
// Пустая строка — на картинке нет непрозрачных точек.
QString headColor(const QImage& sprite, bool green);

}  // namespace fb
