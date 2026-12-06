#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

class Shop;

// Список букетов для каталога (с поиском и фильтрами) или для избранного в профиле (REQ-FUNC-003, REQ-FUNC-004)
class ProductListModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Создаётся магазином")

    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY filterChanged)
    Q_PROPERTY(QString occasion READ occasion WRITE setOccasion NOTIFY filterChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY filterChanged)
    Q_PROPERTY(QString sort READ sort WRITE setSort NOTIFY filterChanged)
    Q_PROPERTY(int maxPrice READ maxPrice WRITE setMaxPrice NOTIFY filterChanged)
    Q_PROPERTY(bool todayOnly READ todayOnly WRITE setTodayOnly NOTIFY filterChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1, NameRole, PriceRole, OldPriceRole, PreviewRole, RatingRole, ReviewsRole,
        TagRole, TodayRole, FavoriteRole, DetailsRole, BgFromRole, BgToRole
    };

    // favoritesOnly — показывать только букеты из избранного
    ProductListModel(Shop* shop, bool favoritesOnly, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString category() const { return m_category; }
    void setCategory(const QString& c);
    QString occasion() const { return m_occasion; }
    void setOccasion(const QString& o);
    QString search() const { return m_search; }
    void setSearch(const QString& s);
    QString sort() const { return m_sort; }
    void setSort(const QString& s);
    int maxPrice() const { return m_maxPrice; }
    void setMaxPrice(int p);
    bool todayOnly() const { return m_todayOnly; }
    void setTodayOnly(bool t);

    Q_INVOKABLE void resetFilters();
    // только букеты, которые флорист выставил на главную
    void setHomeOnly(bool on) { m_homeOnly = on; refresh(); }
    // пересобрать список, например после загрузки каталога с сервера
    void refresh();

    static constexpr int kPriceLimit = 200;   // верх ползунка цены в фильтрах

signals:
    void filterChanged();
    void countChanged();

private:
    void onFavoritesChanged();

    Shop* m_shop;
    bool m_favoritesOnly;
    bool m_homeOnly = false;
    QList<int> m_rows;   // индексы в fb::products()
    QString m_category = QStringLiteral("all");
    QString m_occasion;
    QString m_search;
    QString m_sort = QStringLiteral("pop");
    int m_maxPrice = kPriceLimit;
    bool m_todayOnly = false;
};
