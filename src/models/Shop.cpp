#include "models/Shop.h"

#include <QDate>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QRandomGenerator>
#include <QSettings>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

#include "core/Catalog.h"
#include "core/Packaging.h"
#include "core/Validation.h"

namespace {

// «только что», «5 минут назад», «2 дня назад»…
QString ago(qint64 ms)
{
    const qint64 min = (QDateTime::currentMSecsSinceEpoch() - ms) / 60000;
    if (min < 1)
        return QStringLiteral("только что");
    if (min < 60)
        return QStringLiteral("%1 %2 назад").arg(min).arg(fb::plural(int(min), "минуту", "минуты", "минут"));
    const qint64 h = min / 60;
    if (h < 24)
        return QStringLiteral("%1 %2 назад").arg(h).arg(fb::plural(int(h), "час", "часа", "часов"));
    const qint64 d = h / 24;
    if (d < 7)
        return QStringLiteral("%1 %2 назад").arg(d).arg(fb::plural(int(d), "день", "дня", "дней"));
    if (d < 30)
        return QStringLiteral("%1 %2 назад").arg(d / 7).arg(fb::plural(int(d / 7), "неделю", "недели", "недель"));
    return QStringLiteral("%1 мес. назад").arg(d / 30);
}

QString today()
{
    return QLocale(QLocale::Russian).toString(QDate::currentDate(), QStringLiteral("d MMMM"));
}

}  // namespace

Shop::Shop(QObject* parent)
    : QObject(parent)
    , m_builder(new BouquetBuilder(this))
    , m_cart(new CartModel(this))
    , m_catalog(new ProductListModel(this, false, this))
    , m_favorites(new ProductListModel(this, true, this))
    , m_selection(new ProductListModel(this, false, this))
    , m_hits(new ProductListModel(this, false, this))
{
    // встроенные картинки — в ресурсах приложения, свои цветы флориста — в папке данных
    fb::setSpriteLocations(QStringLiteral("qrc:/qt/qml/FlowerBox/resources/flowers/"),
                           QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/flowers/")).toString(),
                           QStringLiteral("qrc:/qt/qml/FlowerBox/resources/pack/"));
    fb::setPhotoLocation(QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/photos/")).toString());
    m_hits->setHomeOnly(true);
    load();
    connect(m_cart, &CartModel::changed, this, &Shop::save);
    connect(this, &Shop::favoritesChanged, this, &Shop::save);
    connect(this, &Shop::ordersChanged, this, &Shop::save);
    connect(this, &Shop::reviewsChanged, this, &Shop::save);
    connect(this, &Shop::chatChanged, this, &Shop::save);

    // пока есть связь, раз в 4 секунды узнаём статусы заказов и новые сообщения флориста,
    // а каталог с ценами — примерно раз в полминуты
    m_poll.setInterval(4000);
    connect(&m_poll, &QTimer::timeout, this, [this] {
        refreshOrders();
        flushPendingChat();
        refreshChat();
        if (++m_ticks % 8 == 0) {
            loadCatalog();
            loadBuilder();
            refreshInfo();
        }
    });
    connect(&m_api, &ApiClient::connected, this, &Shop::onConnected);
    connect(&m_api, &ApiClient::onlineChanged, this, [this] { m_api.online() ? m_poll.start() : m_poll.stop(); });
    QTimer::singleShot(0, &m_api, &ApiClient::reconnect);
}

void Shop::load()
{
    QSettings s;
    // последние каталог и настройки конструктора с сервера — чтобы и без связи было то, что выставил флорист
    if (s.contains("shop/catalog")) {
        QList<fb::Product> list;
        for (const QJsonValue& v : QJsonDocument::fromJson(s.value("shop/catalog").toByteArray()).array())
            list << fb::productFromJson(v.toObject());
        // примерные букеты прошлой версии в каталог не попадают
        list.removeIf([](const fb::Product& p) { return !fb::isShopBouquet(p); });
        fb::setProducts(list);
    }
    if (s.contains("shop/builder"))
        m_builder->applySettings(fb::builderSettingsFromJson(QJsonDocument::fromJson(s.value("shop/builder").toByteArray()).object()));
    if (s.contains("shop/favorites")) {
        m_liked.clear();
        for (const QVariant& v : s.value("shop/favorites").toList())
            m_liked.insert(v.toInt());
    }
    if (s.contains("shop/orders")) {
        m_orders = s.value("shop/orders").toList();
        m_nextOrder = s.value("shop/nextOrder", m_nextOrder).toInt();
        // заказы демонстрационной версии (без отметки времени) убираем: в истории только настоящие
        m_orders.removeIf([](const QVariant& v) { return !v.toMap().value("remote").toBool(); });
        // заказы, сохранённые до картинок из настоящих цветов, получают картинку своего букета
        for (QVariant& v : m_orders) {
            QVariantMap o = v.toMap();
            const fb::Product* p = fb::findProduct(o.value("productId").toInt());
            if (o.value("preview").toMap().isEmpty() && p) {
                o.insert("preview", fb::productPreview(*p));
                v = o;
            }
        }
    }
    m_info = s.value("shop/info").toMap();
    m_userReviews = s.value("shop/reviews").toMap();
    m_chat = s.value("shop/chat").toList();
    m_pendingChat = s.value("shop/pendingChat").toList();
    m_cart->restore(s.value("shop/cart").toMap());
    emit favoritesChanged();
}

void Shop::save() const
{
    QSettings s;
    QVariantList liked;
    for (int id : m_liked)
        liked << id;
    s.setValue("shop/favorites", liked);
    s.setValue("shop/orders", m_orders);
    s.setValue("shop/nextOrder", m_nextOrder);
    s.setValue("shop/reviews", m_userReviews);
    s.setValue("shop/chat", m_chat);
    s.setValue("shop/pendingChat", m_pendingChat);
    s.setValue("shop/cart", m_cart->save());
}

QVariantList Shop::chat() const
{
    QVariantList all = m_chat;
    all.append(m_pendingChat);
    return all;
}

// ---------- сервер ----------

void Shop::onConnected()
{
    loadCatalog();
    loadBuilder();
    refreshInfo();
    checkSession();
    refreshOrders();
    if (!m_pendingChat.isEmpty())
        flushPendingChat();
    else
        refreshChat();
}

// Контакты магазина и интервалы доставки; последние известные хранятся на телефоне
void Shop::refreshInfo()
{
    m_api.get(QStringLiteral("/api/shop"), [this](bool ok, const QJsonObject& data) {
        if (!ok || data.toVariantMap() == m_info)
            return;
        m_info = data.toVariantMap();
        QSettings().setValue("shop/info", m_info);
        emit infoChanged();
    });
}

void Shop::loadCatalog()
{
    m_api.get(QStringLiteral("/api/catalog"), [this](bool ok, const QJsonObject& data) {
        if (!ok)
            return;
        QList<fb::Product> list;
        for (const QJsonValue& v : data.value("products").toArray())
            list << fb::productFromJson(v.toObject());
        // сервер старой версии ещё присылает примерные букеты — их не показываем
        list.removeIf([](const fb::Product& p) { return !fb::isShopBouquet(p); });
        fb::setProducts(list);
        QSettings().setValue("shop/catalog", QJsonDocument(data.value("products").toArray()).toJson(QJsonDocument::Compact));
        for (ProductListModel* m : { m_catalog, m_favorites, m_selection, m_hits })
            m->refresh();
        emit favoritesChanged();
        emit catalogChanged();
        repriceCart();
        downloadPhotos();
    });
}

void Shop::loadBuilder()
{
    m_api.get(QStringLiteral("/api/builder"), [this](bool ok, const QJsonObject& data) {
        if (!ok)
            return;
        const QByteArray json = QJsonDocument(data).toJson(QJsonDocument::Compact);
        QSettings s;
        if (s.value("shop/builder").toByteArray() == json) {
            downloadCustomFlowers(fb::builderSettingsFromJson(data));   // вдруг фото ещё не скачались
            return;   // ничего не поменялось — не сбрасываем список у покупателя
        }
        s.setValue("shop/builder", json);
        const fb::BuilderSettings settings = fb::builderSettingsFromJson(data);
        m_builder->applySettings(settings);
        repriceCart();
        downloadCustomFlowers(settings);
    });
}

// Цены в корзине всегда как в магазине: флорист мог поменять цену или снять букет, пока тот лежал в корзине
void Shop::repriceCart()
{
    if (m_cart->reprice(m_builder->settings()))
        emit notify(QStringLiteral("Корзина обновлена: в магазине изменились цены или наличие"));
}

// Фото своих цветов флориста хранятся на телефоне: скачиваем те, которых ещё нет
void Shop::downloadCustomFlowers(const fb::BuilderSettings& settings)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/flowers");
    QDir().mkpath(dir);
    QStringList names;
    for (const fb::FlowerKind& k : settings.custom)
        names << k.id + QStringLiteral(".png") << k.id + QStringLiteral("_t.jpg");   // вырезанный цветок и фото бутона
    for (const QString& name : names) {
        const QString file = dir + '/' + name;
        if (QFile::exists(file))
            continue;
        m_api.download(QStringLiteral("/api/flowers/") + name, [this, file, settings](bool ok, const QByteArray& png) {
            QFile f(file);
            if (!ok || png.isEmpty() || !f.open(QIODevice::WriteOnly))
                return;
            f.write(png);
            f.close();
            // картинка появилась — пересоздаём списки, чтобы она загрузилась
            m_builder->applySettings(settings);
            for (ProductListModel* m : { m_catalog, m_favorites, m_selection, m_hits })
                m->refresh();
            emit catalogChanged();
        });
    }
}

// Настоящие фото букетов тоже хранятся на телефоне: каталог виден и без связи
void Shop::downloadPhotos()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/photos");
    QDir().mkpath(dir);
    // старые фото не удаляются: они остаются в истории заказов
    for (const fb::Product& p : fb::products()) {
        if (p.photo.isEmpty())
            continue;
        const QString file = dir + '/' + p.photo;
        if (QFile::exists(file))
            continue;
        m_api.download(QStringLiteral("/api/photos/") + p.photo, [this, file](bool ok, const QByteArray& jpg) {
            QFile f(file);
            if (!ok || jpg.isEmpty() || !f.open(QIODevice::WriteOnly))
                return;
            f.write(jpg);
            f.close();
            for (ProductListModel* m : { m_catalog, m_favorites, m_selection, m_hits })
                m->refresh();
            emit catalogChanged();
        });
    }
}

void Shop::refreshOrders()
{
    m_api.get(QStringLiteral("/api/orders?client=") + m_api.clientId(), [this](bool ok, const QJsonObject& data) {
        if (!ok)
            return;
        bool changed = false;
        for (const QJsonValue& v : data.value("orders").toArray()) {
            const QJsonObject o = v.toObject();
            for (QVariant& item : m_orders) {
                QVariantMap local = item.toMap();
                if (!local.value("remote").toBool() || local.value("number").toInt() != o.value("number").toInt())
                    continue;
                const int status = o.value("status").toInt();
                if (local.value("status").toInt() != status)
                    emit notify(QStringLiteral("Заказ № %1: %2").arg(local.value("number").toInt()).arg(o.value("statusName").toString().toLower()));
                if (local.value("status").toInt() != status || local.value("minutesLeft").toInt() != o.value("minutesLeft").toInt()) {
                    local.insert("status", status);
                    local.insert("statusName", o.value("statusName").toString());
                    local.insert("minutesLeft", o.value("minutesLeft").toInt());
                    local.insert("deliveryMinutes", o.value("deliveryMinutes").toInt());
                    item = local;
                    changed = true;
                }
            }
        }
        if (changed)
            emit ordersChanged();
    });
}

void Shop::refreshChat()
{
    if (m_flushingChat || !m_api.online())
        return;
    m_api.get(QStringLiteral("/api/chat?client=%1&after=%2").arg(m_api.clientId()).arg(m_chatAfter), [this](bool ok, const QJsonObject& data) {
        if (!ok || m_flushingChat)
            return;
        const QJsonArray list = data.value("messages").toArray();
        const bool wasSynced = m_chatSynced;
        bool changed = false;
        if (!m_chatSynced) {
            m_chatSynced = true;
            if (!m_chat.isEmpty()) {
                m_chat.clear();
                changed = true;
            }
        }
        for (const QJsonValue& v : list) {
            const QJsonObject m = v.toObject();
            m_chatAfter = std::max(m_chatAfter, m.value("id").toInt());
            m_chat << m.toVariantMap();
            changed = true;
            // ответ флориста показываем подсказкой, если это новое сообщение во время работы
            if (wasSynced && m.value("from").toString() == QLatin1String("florist"))
                emit notify(QStringLiteral("Флорист: ") + m.value("text").toString());
        }
        if (changed)
            emit chatChanged();
    });
}

void Shop::flushPendingChat()
{
    if (m_flushingChat || m_pendingChat.isEmpty() || !m_api.online())
        return;
    m_flushingChat = true;
    const QVariantMap item = m_pendingChat.first().toMap();
    m_api.post(QStringLiteral("/api/chat"),
               { { "client", m_api.clientId() },
                 { "name", item.value("name").toString() },
                 { "text", item.value("text").toString() } },
               [this](bool ok, const QJsonObject&) {
                   m_flushingChat = false;
                   if (!ok)
                       return;
                   if (!m_pendingChat.isEmpty())
                       m_pendingChat.removeFirst();
                   if (!m_pendingChat.isEmpty()) {
                       emit chatChanged();
                       flushPendingChat();
                   } else {
                       refreshChat();
                       emit chatChanged();
                   }
               });
}

bool Shop::sendChat(const QString& text, const QString& name)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > 1000)
        return false;
    m_pendingChat << QVariantMap {
        { "from", QStringLiteral("client") },
        { "text", trimmed },
        { "name", name },
        { "time", double(QDateTime::currentMSecsSinceEpoch()) },
        { "pending", true }
    };
    emit chatChanged();
    if (m_api.online())
        flushPendingChat();
    return true;
}

// ---------- вход ----------

void Shop::startLogin(const QString& phone)
{
    if (!m_api.online()) {
        emit loginCode({}, {}, {}, QStringLiteral("Нет связи с магазином — попробуйте позже"));
        return;
    }
    m_api.post(QStringLiteral("/api/auth/start"), { { "phone", phone } }, [this](bool ok, const QJsonObject& data) {
        if (!ok)
            emit loginCode({}, {}, {}, data.value("error").toString(QStringLiteral("Нет связи с магазином")));
        else
            emit loginCode(data.value("mode").toString(), data.value("link").toString(), data.value("code").toString(), {});
    });
}

void Shop::verifyLogin(const QString& phone, const QString& code)
{
    if (!m_api.online()) {
        emit loginFinished(false, {}, {}, QStringLiteral("Нет связи с магазином — попробуйте позже"));
        return;
    }
    m_api.post(QStringLiteral("/api/auth/verify"), { { "phone", phone }, { "code", code } }, [this](bool ok, const QJsonObject& data) {
        finishLogin(ok, data);
    });
}
void Shop::finishLogin(bool ok, const QJsonObject& data)
{
    if (!ok) {
        emit loginFinished(false, {}, {}, data.value("error").toString(QStringLiteral("Нет связи с сервером")));
        return;
    }
    m_api.setToken(data.value("token").toString());
    emit loginFinished(true, data.value("phone").toString(), data.value("name").toString(), {});
    refreshOrders();
}

void Shop::registerUser(const QString& name, const QString& phone, const QString& password)
{
    // те же правила, что на сервере, — ошибка видна сразу, без запроса
    for (const QString& err : { fb::check::name(name), fb::check::phone(phone), fb::check::password(password) }) {
        if (!err.isEmpty()) {
            emit loginFinished(false, {}, {}, err);
            return;
        }
    }
    if (!m_api.online()) {
        emit loginFinished(false, {}, {}, QStringLiteral("Нет связи с магазином — регистрация недоступна"));
        return;
    }
    m_api.post(QStringLiteral("/api/auth/register"), { { "name", name }, { "phone", phone }, { "password", password } },
               [this](bool ok, const QJsonObject& data) { finishLogin(ok, data); });
}

void Shop::loginWithPassword(const QString& phone, const QString& password)
{
    if (!m_api.online()) {
        emit loginFinished(false, {}, {}, QStringLiteral("Нет связи с магазином — попробуйте позже"));
        return;
    }
    m_api.post(QStringLiteral("/api/auth/login"), { { "phone", phone }, { "password", password } },
               [this](bool ok, const QJsonObject& data) { finishLogin(ok, data); });
}

void Shop::checkSession()
{
    if (m_api.token().isEmpty())
        return;
    m_api.get(QStringLiteral("/api/auth/me"), [this](bool ok, const QJsonObject& data) {
        // 401 — токен отозван; при обрыве связи ok тоже false, но тогда в ответе нет «Вход устарел»
        if (!ok && data.value("error").toString() == QLatin1String("Вход устарел")) {
            m_api.setToken({});
            emit sessionExpired();
        }
    });
}

void Shop::logout()
{
    if (m_api.online() && !m_api.token().isEmpty())
        m_api.post(QStringLiteral("/api/auth/logout"), {}, nullptr);
    m_api.setToken({});
}

void Shop::deleteAccount()
{
    if (!m_api.online() || m_api.token().isEmpty()) {
        emit accountDeleted(false, QStringLiteral("Нет связи с магазином — попробуйте позже"));
        return;
    }
    m_api.post(QStringLiteral("/api/auth/delete"), {}, [this](bool ok, const QJsonObject& data) {
        if (!ok) {
            emit accountDeleted(false, data.value("error").toString(QStringLiteral("Не удалось удалить аккаунт")));
            return;
        }
        m_api.setToken({});
        emit accountDeleted(true, {});
    });
}

QVariantList Shop::promos() const
{
    QVariantList list;
    for (const fb::Product& p : fb::products())
        if (p.oldPrice > p.price || p.tag == QLatin1String("new"))
            list << QVariantMap { { "productId", p.id }, { "name", p.name }, { "price", p.price },
                                  { "oldPrice", p.oldPrice > p.price ? p.oldPrice : 0 }, { "details", p.details } };
    return list;
}

QVariantMap Shop::productOrFirst(int productId) const
{
    if (fb::findProduct(productId) || fb::products().isEmpty())
        return product(productId);
    return product(fb::products().first().id);
}

// ---------- товары и избранное ----------

int Shop::favoritesTotal() const
{
    int sum = 0;
    for (int id : m_liked)
        if (const fb::Product* p = fb::findProduct(id))
            sum += p->price;
    return sum;
}

void Shop::toggleFavorite(int productId)
{
    if (!m_liked.remove(productId))
        m_liked.insert(productId);
    emit favoritesChanged();
}

void Shop::addToCart(int productId)
{
    if (const fb::Product* p = fb::findProduct(productId))
        m_cart->addProduct(*p);
}

void Shop::addConfigured(int productId, int sizeIndex, const QStringList& extraIds, int quantity)
{
    if (const fb::Product* p = fb::findProduct(productId))
        m_cart->addProduct(*p, sizeIndex, extraIds, quantity);
}

void Shop::addFavoritesToCart()
{
    for (const fb::Product& p : fb::products())
        if (m_liked.contains(p.id))
            m_cart->addProduct(p);
}

QVariantMap Shop::product(int productId) const
{
    const fb::Product* p = fb::findProduct(productId);
    if (!p)
        return {};
    QVariantList sizes;
    for (const fb::SizeOption& s : fb::sizeOptions(*p))
        sizes << QVariantMap { { "id", s.id }, { "note", s.note }, { "price", s.price } };
    QVariantList extras;
    for (const fb::Extra& e : fb::extras())
        extras << QVariantMap { { "id", e.id }, { "name", e.name }, { "price", e.price } };
    return { { "productId", p->id }, { "name", p->name }, { "price", p->price }, { "oldPrice", p->oldPrice },
             { "preview", fb::productPreview(*p) }, { "rating", p->rating }, { "reviews", p->reviews }, { "tag", p->tag },
             { "today", p->today }, { "details", p->details }, { "bgFrom", p->bgFrom }, { "bgTo", p->bgTo },
             { "composition", p->composition }, { "sizes", sizes }, { "extras", extras } };
}

// ---------- отзывы ----------

QVariantList Shop::reviews(int productId) const
{
    // только настоящие отзывы покупателей с сервера
    return m_remoteReviews.value(productId);
}
void Shop::requestReviews(int productId)
{
    if (!m_api.online())
        return;
    m_api.get(QStringLiteral("/api/reviews?product=%1").arg(productId), [this, productId](bool ok, const QJsonObject& data) {
        if (!ok)
            return;
        const fb::Product* p = fb::findProduct(productId);
        const QString about = p ? QStringLiteral(" · «%1»").arg(p->name) : QString();
        QVariantList list;
        for (const QJsonValue& v : data.value("reviews").toArray()) {
            QVariantMap r = v.toObject().toVariantMap();
            r.insert("when", ago(qint64(r.value("time").toDouble())) + about);
            r.insert("mine", r.value("client").toString() == m_api.clientId());
            list << r;
        }
        m_remoteReviews.insert(productId, list);
        emit reviewsChanged();
    });
}

bool Shop::addReview(int productId, int stars, const QString& text, const QString& author)
{
    if (!m_api.online() || !fb::check::review(text).isEmpty())
        return false;
    m_api.post(QStringLiteral("/api/reviews"), { { "product", productId }, { "stars", std::clamp(stars, 1, 5) }, { "text", text.trimmed() },
                                                 { "author", author.isEmpty() ? QStringLiteral("Покупатель") : author },
                                                 { "client", m_api.clientId() } },
               [this, productId](bool ok, const QJsonObject&) {
                   if (ok) {
                       requestReviews(productId);
                       loadCatalog();   // средняя оценка букета пересчиталась
                   }
               });
    return true;
}
// ---------- заказы ----------

void Shop::placeOrder(const QString& deliverySlot, const QString& recipient, const QString& address,
                      const QString& note, const QString& payment, const QString& recipientPhone)
{
    if (m_cart->count() == 0)
        return;
    const QVariantMap extra { { "slot", deliverySlot }, { "recipient", recipient }, { "address", address } };
    // заказ принимает только магазин: без связи он не оформляется, корзина остаётся
    if (!m_api.online()) {
        emit orderFailed(QStringLiteral("Нет связи с магазином — заказ не отправлен. Проверьте интернет и попробуйте ещё раз"));
        return;
    }
    QJsonArray items;
    for (int r = 0; r < m_cart->rowCount(); ++r)
        items << m_cart->orderItem(r);
    // total — сумма, которую видел покупатель: сервер считает свою и не примет заказ, если они разошлись
    m_api.post(QStringLiteral("/api/orders"),
               { { "client", m_api.clientId() }, { "items", items }, { "total", m_cart->total() }, { "promo", m_cart->promo() },
                 { "slot", deliverySlot }, { "recipient", recipient }, { "recipientPhone", recipientPhone },
                 { "address", address }, { "note", note }, { "payment", payment } },
               [this, extra](bool ok, const QJsonObject& data) {
                   if (!ok) {
                       emit orderFailed(data.value("error").toString(QStringLiteral("Не удалось отправить заказ — попробуйте ещё раз")));
                       // цены или наличие изменились — сразу берём свежие, корзина пересчитается
                       loadCatalog();
                       loadBuilder();
                       refreshInfo();
                       return;
                   }
                   QVariantMap e = extra;
                   e.insert("remote", true);
                   e.insert("status", data.value("status").toInt());
                   e.insert("statusName", data.value("statusName").toString());
                   placeLocally(data.value("number").toInt(), e);
               });
}

void Shop::placeLocally(int number, const QVariantMap& extra)
{
    const QModelIndex first = m_cart->index(0);
    const int more = m_cart->rowCount() - 1;
    QString title = first.data(CartModel::TitleRole).toString();
    if (more > 0)
        title += QStringLiteral(" и ещё %1").arg(more);
    const int productId = first.data(CartModel::ProductIdRole).toInt();

    QVariantMap o = extra;
    o.insert("number", number);
    o.insert("date", today());
    o.insert("title", title);
    o.insert("total", m_cart->total());
    o.insert("items", m_cart->count());
    // без сервера экран отслеживания показывает этап по времени с оформления
    o.insert("created", QDateTime::currentMSecsSinceEpoch());
    o.insert("productId", productId);
    o.insert("preview", first.data(CartModel::PreviewRole));
    // что именно заказано — чтобы заказ можно было повторить
    o.insert("cart", m_cart->save());
    m_orders.prepend(o);
    m_cart->clear();
    emit ordersChanged();
    emit orderPlaced(number);
}

void Shop::cancelOrder(int number)
{
    if (!m_api.online()) {
        emit orderCancelled(false, QStringLiteral("Нет связи с магазином — отменить заказ сейчас нельзя"));
        return;
    }
    m_api.post(QStringLiteral("/api/orders/cancel"), { { "client", m_api.clientId() }, { "number", number } },
               [this, number](bool ok, const QJsonObject& data) {
                   if (!ok) {
                       emit orderCancelled(false, data.value("error").toString(QStringLiteral("Не удалось отменить заказ — попробуйте ещё раз")));
                       return;
                   }
                   for (QVariant& item : m_orders) {
                       QVariantMap local = item.toMap();
                       if (local.value("number").toInt() != number)
                           continue;
                       local.insert("status", data.value("status").toInt());
                       local.insert("statusName", data.value("statusName").toString());
                       item = local;
                   }
                   emit ordersChanged();
                   emit orderCancelled(true, {});
               });
}

int Shop::repeatOrder(int number)
{
    const QVariantMap o = order(number);
    if (o.isEmpty())
        return 0;
    if (o.contains("cart"))
        return m_cart->addSaved(o.value("cart").toMap(), m_builder->settings());
    // заказ оформлен до того, как в нём стал храниться состав: известен только первый букет
    const fb::Product* p = fb::findProduct(o.value("productId").toInt());
    if (!p)
        return 0;
    m_cart->addProduct(*p);
    return 1;
}

QVariantMap Shop::order(int number) const
{
    for (const QVariant& v : m_orders)
        if (v.toMap().value("number").toInt() == number)
            return v.toMap();
    return {};
}
