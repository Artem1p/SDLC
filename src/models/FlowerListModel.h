#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include "core/Flowers.h"

// Цветы и зелень конструктора и выбранное количество каждого (REQ-FUNC-005).
// Список и цены задаёт флорист на сервере (applySettings); пока связи не было, список пуст.
class FlowerListModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Создаётся конструктором букета")

public:
    enum Role { IdRole = Qt::UserRole + 1, NameRole, PriceRole, GreenRole, CountRole, GroupStartRole, SpriteRole, ColorRole };

    struct Flower : fb::FlowerKind {
        int count = 0;
    };

    explicit FlowerListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void change(int row, int delta);
    // количество, введённое с клавиатуры: обрезается до 0…kMaxPerType
    Q_INVOKABLE void setCount(int row, int count);

    // новый состав и цены; выбранное количество сохраняется у цветов, которые остались в продаже
    void apply(const QList<fb::FlowerKind>& kinds);

    int stems() const;
    int flowerTypes() const;
    int sum() const;
    const QList<Flower>& items() const { return m_items; }

    static constexpr int kMaxPerType = 51;

signals:
    void countsChanged();

private:
    QList<Flower> m_items;
};
