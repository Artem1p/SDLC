#pragma once

#include <QHash>
#include <QSet>
#include <QJsonArray>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include "core/Catalog.h"
#include "core/Delivery.h"
#include "core/Flowers.h"
#include "server/HttpServer.h"
#include "server/TelegramBot.h"

class QUdpSocket;

// Сервер магазина: API для приложения (каталог, вход по коду, заказы, чат, отзывы), Telegram-бот,
// поиск по сети и данные для панели флориста. Всё хранится в JSON-файлах в папке данных программы.
class ShopServer : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool running READ running CONSTANT)
    Q_PROPERTY(QString error READ error CONSTANT)
    Q_PROPERTY(QStringList addresses READ addresses CONSTANT)
    Q_PROPERTY(QString dataPath READ dataPath CONSTANT)
    Q_PROPERTY(QString botStatus READ botStatus NOTIFY botChanged)
    Q_PROPERTY(bool botConfigured READ botConfigured NOTIFY botChanged)
    Q_PROPERTY(QVariantList orders READ orders NOTIFY ordersChanged)
    Q_PROPERTY(QVariantList chats READ chats NOTIFY chatsChanged)
    Q_PROPERTY(int unread READ unread NOTIFY chatsChanged)
    Q_PROPERTY(QVariantList reviews READ reviews NOTIFY reviewsChanged)
    Q_PROPERTY(QVariantList products READ products NOTIFY catalogChanged)
    // настройки конструктора: цветы, цены, упаковки, цвета
    Q_PROPERTY(QVariantMap builder READ builder NOTIFY builderChanged)
    Q_PROPERTY(QVariantList users READ users NOTIFY usersChanged)
    // название, телефон, часы работы и скорость доставки — их видит покупатель
    Q_PROPERTY(QVariantMap shop READ shop NOTIFY shopChanged)
    Q_PROPERTY(QStringList log READ log NOTIFY logChanged)

public:
    explicit ShopServer(QObject* parent = nullptr);

    static constexpr quint16 kPort = 8080;
    static constexpr int kCodeMinutes = 5;        // код входа действует 5 минут
    static constexpr int kMinPassword = 6;
    static constexpr int kSessionDays = 30;       // вход без запуска приложения действует столько дней
    static constexpr int kLoginTries = 5;         // неверных паролей подряд
    static constexpr int kLoginBlockMinutes = 10; // после этого вход по номеру закрыт
    static constexpr int kCodeEverySeconds = 30;  // новый код — не чаще
    static constexpr int kBackups = 7;            // сколько ежедневных копий базы хранить
    static constexpr int kCancelled = 4;          // статус «отменён»

    bool running() const { return m_running; }
    QString error() const { return m_http.errorString(); }
    QStringList addresses() const;
    QString dataPath() const { return m_dir; }
    QString botStatus() const { return m_bot.status(); }
    bool botConfigured() const { return !m_botToken.isEmpty(); }
    QVariantList orders() const;
    QVariantList chats() const;
    int unread() const;
    QVariantList reviews() const;
    QVariantList products() const;
    QVariantMap builder() const { return m_builder.toJson().toVariantMap(); }
    QVariantList users() const;
    QVariantMap shop() const;
    QStringList log() const { return m_log; }

    // действия флориста из панели
    Q_INVOKABLE void setStatus(int number, int status);
    Q_INVOKABLE void reply(const QString& client, const QString& text);
    Q_INVOKABLE void markRead(const QString& client);
    Q_INVOKABLE void answerReview(int product, int id, const QString& answer);
    Q_INVOKABLE void deleteReview(int product, int id);
    Q_INVOKABLE void updateProduct(int id, int price, int oldPrice, bool today);
    // правка букета из формы панели: name, details, tag, occasions. Возвращает текст ошибки или "".
    Q_INVOKABLE QString editProduct(int id, const QVariantMap& form);
    // стереть удалённый букет насовсем: с фото и отзывами, вернуть его уже нельзя
    Q_INVOKABLE QString deleteProduct(int id);
    // настройки магазина из формы панели: name, phone, address, openHour, closeHour, deliveryMinutes, prepareMinutes
    Q_INVOKABLE QString setShop(const QVariantMap& form);
    // удалённый букет пропадает из каталога и с главной; его можно вернуть
    Q_INVOKABLE void setProductHidden(int id, bool hidden);
    Q_INVOKABLE void setProductHome(int id, bool home);
    Q_INVOKABLE void setFlowerEnabled(const QString& id, bool enabled);
    Q_INVOKABLE void setFlowerPrice(const QString& id, int price);
    Q_INVOKABLE void setPackEnabled(const QString& id, bool enabled);
    Q_INVOKABLE void setColorEnabled(int index, bool enabled);

    // Свой цветок с фото: фото (file:///…) обрабатывается и раздаётся приложению. Возвращает текст ошибки или "".
    // tolerance — насколько смело убирать фон (6…45)
    Q_INVOKABLE QString addFlower(const QString& name, const QString& price, bool green, const QString& photoUrl, bool removeBackground,
                                  int tolerance = 18);
    // что получится из фото до сохранения: {error, sprite, thumb} — адреса временных картинок
    Q_INVOKABLE QVariantMap previewFlower(const QString& photoUrl, bool removeBackground, int tolerance);
    Q_INVOKABLE QString deleteFlower(const QString& id);
    Q_INVOKABLE QString flowerImage(const QString& id) const { return fb::spriteUrl(id); }
    Q_INVOKABLE QString flowerThumb(const QString& id) const { return fb::thumbUrl(id); }
    // настоящее фото букета (file:///…) вместо рисунка из цветов. Возвращает текст ошибки или "".
    Q_INVOKABLE QString setProductPhoto(int id, const QString& photoUrl);
    // Новый букет из формы панели: name, price, oldPrice, details, tag, today, home, occasions,
    // flowers [{sprite, count}], pack, color. Возвращает текст ошибки или "".
    Q_INVOKABLE QString addProduct(const QVariantMap& form);
    // картинка букета для предпросмотра в форме
    Q_INVOKABLE QVariantMap previewFor(const QVariantList& flowers, const QString& pack, int color) const;
    Q_INVOKABLE void setBotToken(const QString& token);

    struct Order {
        int number = 0;
        QString client, phone;
        int status = 0;            // 0 принят, 1 собран, 2 в пути, 3 вручён, 4 отменён
        qint64 created = 0, deliverAt = 0;
        double total = 0;
        QString slot, recipient, address, note, payment;
        QJsonArray items;
        QString recipientPhone;    // кому звонить курьеру
    };
    struct Session {
        QString phone;
        qint64 expires = 0;        // вход действует kSessionDays после последнего запуска приложения
    };
    struct Attempts {
        int fails = 0;
        qint64 blockedUntil = 0;
    };
    struct Message {
        int id = 0;
        QString from;              // client или florist
        QString text;
        qint64 time = 0;
    };
    struct Chat {
        QString name;
        QList<Message> messages;
        int unread = 0;
    };
    struct Review {
        int id = 0;
        QString author;
        int stars = 5;
        bool photo = false;
        int helpful = 0;
        qint64 time = 0;
        QString text, answer, client;
    };
    struct User {
        QString name;
        qint64 chatId = 0;         // Telegram, куда слать коды и статусы
        QString salt;              // пароль хранится только как PBKDF2-хеш с солью
        QString hash;
    };
    struct Code {
        QString code;
        qint64 expires = 0;
        int tries = 0;
        qint64 sent = 0;
    };

    // Код входа в ответе сервера, когда бота нет, — только для проверок: так войти мог бы любой, кто знает номер
    void setDemoCodes(bool on) { m_demoCodes = on; }

signals:
    void ordersChanged();
    void chatsChanged();
    void reviewsChanged();
    void catalogChanged();
    void botChanged();
    void builderChanged();
    void usersChanged();
    void shopChanged();
    void logChanged();

private:
    void setupRoutes();
    void onBotMessage(qint64 chatId, const QString& text, const QString& firstName);
    void addLog(const QString& line);
    void load();
    void save();
    void saveCatalog();
    QString userOf(const HttpRequest& req) const;
    static bool writeFile(const QString& path, const QByteArray& data);
    void backup();
    // проверка и пересчёт заказа: items заменяются проверенными, total — сумма по ценам магазина
    QString checkOrder(const QJsonObject& body, QJsonArray* items, double* total) const;
    QString priceItems(const QJsonArray& in, QJsonArray* items, int* goods) const;
    // файл сайта магазина (index.html, style.css…) или ответ 404
    HttpResponse webFile(const QString& path) const;
    QJsonObject publicOrder(const Order& o) const;
    void changeStatus(Order& o, int status);
    QJsonObject publicShop() const;
    QJsonObject reviewJson(const Review& r) const;
    QJsonObject session(const QString& phone);   // новый токен входа для ответа приложению
    QJsonObject withRating(const fb::Product& p) const;
    static QString passwordHash(const QString& password, const QString& salt);
    QString savePhoto(int productId, const QString& photoUrl, QString* file);
    int m_previewCount = 0;

    HttpServer m_http;
    TelegramBot m_bot;
    QUdpSocket* m_discovery = nullptr;
    bool m_running = false;
    QString m_dir;
    QString m_botToken;
    QStringList m_log;

    QList<fb::Product> m_catalog;
    QSet<int> m_hidden;                    // удалённые флористом букеты
    fb::BuilderSettings m_builder = fb::defaultBuilderSettings();
    fb::ShopInfo m_shop;
    QList<Order> m_orders;
    QHash<QString, Chat> m_chats;          // по номеру установки приложения
    QHash<int, QList<Review>> m_reviews;   // по id букета
    QHash<QString, User> m_users;          // по телефону
    QHash<QString, Code> m_codes;          // по телефону
    QHash<QString, QString> m_links;       // одноразовая ссылка на бота → телефон
    QHash<QString, Session> m_sessions;    // токен входа → телефон и срок
    QHash<QString, Attempts> m_loginFails; // неверные пароли по телефону
    bool m_demoCodes = false;
    QString m_backupDay;                   // за какой день уже сделана копия базы
    int m_nextOrder = 2001;
    int m_nextId = 1;
    int m_nextProduct = 1;
    int m_nextFlower = 1;
};
