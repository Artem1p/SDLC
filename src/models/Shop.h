#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include "core/Catalog.h"
#include "models/BouquetBuilder.h"
#include "models/CartModel.h"
#include "models/ProductListModel.h"
#include "net/ApiClient.h"

// Магазин: каталог, избранное, корзина, заказы, отзывы, чат и вход — общие для всех вкладок.
// Когда есть связь с сервером, каталог, заказы, отзывы и чат идут через него; без связи приложение
// работает автономно на встроенных данных. Корзина, избранное и заказы сохраняются между запусками.
class Shop : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(ApiClient* api READ api CONSTANT)
    // конструктор букета: цветы, цены и упаковки приходят с сервера
    Q_PROPERTY(BouquetBuilder* builder READ builder CONSTANT)
    Q_PROPERTY(ProductListModel* catalog READ catalog CONSTANT)
    Q_PROPERTY(ProductListModel* favorites READ favorites CONSTANT)
    // подборка для экрана «По поводу» — свои фильтры, не мешают каталогу
    Q_PROPERTY(ProductListModel* selection READ selection CONSTANT)
    // хиты продаж на главной — все букеты по популярности, без фильтров каталога
    Q_PROPERTY(ProductListModel* hits READ hits CONSTANT)
    Q_PROPERTY(CartModel* cart READ cart CONSTANT)
    Q_PROPERTY(int favoritesTotal READ favoritesTotal NOTIFY favoritesChanged)
    // сколько букетов выставил флорист (0 — каталог пока пуст)
    Q_PROPERTY(int productTotal READ productTotal NOTIFY catalogChanged)
    // История заказов для профиля, новые сверху (REQ-FUNC-010)
    Q_PROPERTY(QVariantList orders READ orders NOTIFY ordersChanged)
    // Переписка с флористом, включая сообщения в офлайн-очереди до подключения сервера
    Q_PROPERTY(QVariantList chat READ chat NOTIFY chatChanged)
    // О магазине: name, phone, address, hours, slots (интервалы доставки на сейчас), deliveryMinutes
    Q_PROPERTY(QVariantMap info READ info NOTIFY infoChanged)

public:
    explicit Shop(QObject* parent = nullptr);

    ApiClient* api() { return &m_api; }
    BouquetBuilder* builder() const { return m_builder; }
    ProductListModel* catalog() const { return m_catalog; }
    ProductListModel* favorites() const { return m_favorites; }
    ProductListModel* selection() const { return m_selection; }
    ProductListModel* hits() const { return m_hits; }
    CartModel* cart() const { return m_cart; }
    int favoritesTotal() const;
    int productTotal() const { return int(fb::products().size()); }
    QVariantList orders() const { return m_orders; }
    QVariantList chat() const;
    QVariantMap info() const { return m_info; }

    Q_INVOKABLE bool isFavorite(int productId) const { return m_liked.contains(productId); }
    Q_INVOKABLE void toggleFavorite(int productId);
    Q_INVOKABLE void addToCart(int productId);
    // из карточки букета: размер 0..2, дополнения, количество
    Q_INVOKABLE void addConfigured(int productId, int sizeIndex, const QStringList& extraIds, int quantity);
    Q_INVOKABLE void addFavoritesToCart();

    // Всё о букете для карточки: поля товара, размеры, состав, дополнения
    Q_INVOKABLE QVariantMap product(int productId) const;
    // Отзывы: с сервера (после requestReviews) или встроенные
    Q_INVOKABLE QVariantList reviews(int productId) const;
    Q_INVOKABLE void requestReviews(int productId);
    // false — нет связи или текст не прошёл проверку
    Q_INVOKABLE bool addReview(int productId, int stars, const QString& text, const QString& author);

    // Оформляет корзину как заказ; результат — сигнал orderPlaced с номером
    Q_INVOKABLE void placeOrder(const QString& deliverySlot, const QString& recipient, const QString& address,
                                const QString& note, const QString& payment, const QString& recipientPhone = {});
    Q_INVOKABLE QVariantMap order(int number) const;
    // Отмена заказа, пока букет не собран; результат — сигнал orderCancelled
    Q_INVOKABLE void cancelOrder(int number);
    // Кладёт в корзину то же, что было в заказе, по сегодняшним ценам. Возвращает, сколько строк добавлено:
    // букеты, снятые с продажи, пропускаются
    Q_INVOKABLE int repeatOrder(int number);
    // свежие интервалы доставки — перед оформлением заказа
    Q_INVOKABLE void refreshInfo();

    // Отправляет сообщение в поддержку (если связи нет — сохраняет в очередь и досылает при подключении)
    Q_INVOKABLE bool sendChat(const QString& text, const QString& name);

    // Вход по номеру: код приходит в Telegram (или показывается, если бот не настроен / нет сервера)
    Q_INVOKABLE void startLogin(const QString& phone);
    Q_INVOKABLE void verifyLogin(const QString& phone, const QString& code);
    // Обычный вход: регистрация и вход по номеру и паролю (нужна связь с сервером)
    Q_INVOKABLE void registerUser(const QString& name, const QString& phone, const QString& password);
    Q_INVOKABLE void loginWithPassword(const QString& phone, const QString& password);
    Q_INVOKABLE void logout();
    // удалить аккаунт на сервере (имя, телефон, пароль, Telegram); результат — accountDeleted
    Q_INVOKABLE void deleteAccount();
    // есть ли действующий вход на сервере
    Q_INVOKABLE bool hasSession() const { return !m_api.token().isEmpty(); }
    // букет из каталога или, если его удалили, первый доступный (для баннеров на главной)
    Q_INVOKABLE QVariantMap productOrFirst(int productId) const;
    // букеты со скидкой и новинки — для уведомлений и баннера на главной
    Q_INVOKABLE QVariantList promos() const;

signals:
    void favoritesChanged();
    void ordersChanged();
    void reviewsChanged();
    void chatChanged();
    void orderPlaced(int number);
    void orderFailed(const QString& error);
    void orderCancelled(bool ok, const QString& error);
    void infoChanged();
    // mode: link — открыть ссылку на бота, sent — код уже в Telegram, demo/offline — код показан в code
    void loginCode(const QString& mode, const QString& link, const QString& code, const QString& error);
    void loginFinished(bool ok, const QString& phone, const QString& name, const QString& error);
    // сохранённый вход больше не действует (токен отозван на сервере)
    void sessionExpired();
    void accountDeleted(bool ok, const QString& error);
    void catalogChanged();
    // короткое сообщение для всплывающей подсказки: новый статус заказа, ответ флориста
    void notify(const QString& text);

private:
    void load();
    void save() const;
    void onConnected();
    void loadCatalog();
    void refreshOrders();
    void refreshChat();
    void flushPendingChat();
    void loadBuilder();
    void repriceCart();
    void downloadCustomFlowers(const fb::BuilderSettings& settings);
    void downloadPhotos();
    void checkSession();
    void finishLogin(bool ok, const QJsonObject& data);
    void placeLocally(int number, const QVariantMap& extra);

    ApiClient m_api;
    QTimer m_poll;
    int m_ticks = 0;
    QSet<int> m_liked;
    QVariantList m_orders;
    QVariantMap m_userReviews;                 // свои отзывы без сервера: id букета → список
    QHash<int, QVariantList> m_remoteReviews;  // отзывы с сервера
    QVariantList m_chat;
    QVariantList m_pendingChat;
    bool m_flushingChat = false;
    bool m_chatSynced = false;
    QVariantMap m_info;
    int m_chatAfter = 0;
    int m_nextOrder = 1043;
    BouquetBuilder* m_builder;
    CartModel* m_cart;
    ProductListModel* m_catalog;
    ProductListModel* m_favorites;
    ProductListModel* m_selection;
    ProductListModel* m_hits;
};
