#pragma once

#include <QAbstractListModel>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <QJsonObject>

#include "core/Catalog.h"
#include "core/Pricing.h"

class BouquetBuilder;

// Корзина: готовые букеты и букеты из конструктора, промокод, итог и доставка (REQ-FUNC-008).
// Суммы со скидкой — в BYN с копейками (double), остальные — целые BYN.
class CartModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Создаётся магазином")

    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int goods READ goods NOTIFY changed)
    Q_PROPERTY(double discount READ discount NOTIFY changed)
    Q_PROPERTY(int delivery READ delivery NOTIFY changed)
    Q_PROPERTY(double total READ total NOTIFY changed)
    Q_PROPERTY(int toFreeDelivery READ toFreeDelivery NOTIFY changed)
    Q_PROPERTY(QString promo READ promo NOTIFY changed)
    Q_PROPERTY(int promoPercent READ promoPercent NOTIFY changed)

public:
    enum Role {
        TitleRole = Qt::UserRole + 1, DetailsRole, PriceRole, QuantityRole, CustomRole,
        PreviewRole, BgFromRole, BgToRole, ProductIdRole
    };

    struct Item {
        int productId = -1;      // -1 — букет из конструктора
        QString size;            // S, M, L у готового букета
        QStringList extras;      // id дополнений
        QString title;
        QString details;
        int price = 0;           // за штуку, с размером и дополнениями
        int quantity = 1;
        QVariantMap preview;     // картинка своего букета
        QString bgFrom;
        QString bgTo;
        QVariantMap recipe;      // состав и упаковка своего букета — по ним цену пересчитывает сервер
    };

    explicit CartModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    int goods() const { return totals().goods; }
    double discount() const { return totals().discountCents / 100.0; }
    int delivery() const { return totals().delivery; }
    double total() const { return totals().totalCents / 100.0; }
    int toFreeDelivery() const { return totals().toFreeDelivery; }
    QString promo() const { return m_promo; }
    int promoPercent() const { return fb::promoPercent(m_promo); }

    // sizeIndex — 0..2 (S, M, L), extraIds — id из fb::extras()
    void addProduct(const fb::Product& p, int sizeIndex = 1, const QStringList& extraIds = {}, int quantity = 1);
    Q_INVOKABLE void addBouquet(BouquetBuilder* builder);
    Q_INVOKABLE void change(int row, int delta);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void clear();
    // true — промокод принят
    Q_INVOKABLE bool applyPromo(const QString& code);

    // строка заказа для сервера: что это за букет (без цены на веру — её сервер считает сам)
    QJsonObject orderItem(int row) const;
    // цены по свежему каталогу и настройкам конструктора; букеты, которых больше нет, убираются.
    // Возвращает true, если что-то изменилось.
    bool reprice(const fb::BuilderSettings& settings);

    // для сохранения между запусками
    QVariantMap save() const;
    void restore(const QVariantMap& data);
    // добавляет сохранённые строки (повтор заказа) по сегодняшним ценам; возвращает, сколько добавлено
    int addSaved(const QVariantMap& data, const fb::BuilderSettings& settings);

    static constexpr int kMaxQuantity = 20;

signals:
    void changed();

private:
    fb::CartTotals totals() const;
    void append(const Item& item);

    QList<Item> m_items;
    QString m_promo;
};
