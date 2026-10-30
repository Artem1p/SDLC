#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

// Виды цветов и зелени для конструктора и выбранное количество каждого (REQ-FUNC-005)
class FlowerListModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Создаётся конструктором букета")

public:
    enum Role { IdRole = Qt::UserRole + 1, NameRole, PriceRole, GreenRole, CountRole, ColorRole, GroupStartRole };

    struct Flower {
        QString id;
        QString name;
        int price;      // BYN за стебель или ветку
        bool green;     // зелень и декор не считаются видом цветов
        QString color;  // цвет кружка-иконки в списке
        int count = 0;
    };

    explicit FlowerListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void change(int row, int delta);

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
