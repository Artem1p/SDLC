#include "server/ShopServer.h"

#include "core/Packaging.h"
#include "core/Pricing.h"
#include "core/Validation.h"
#include "server/FlowerImage.h"

#include <QUrl>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QPasswordDigestor>
#include <QNetworkInterface>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QUdpSocket>

#include <algorithm>

namespace {

const QStringList kStatus { QStringLiteral("Принят"), QStringLiteral("Собран"), QStringLiteral("В пути"), QStringLiteral("Вручён"),
                            QStringLiteral("Отменён") };

qint64 now() { return QDateTime::currentMSecsSinceEpoch(); }

// +375 (29) 123-45-67 → +375291234567
QString normPhone(const QString& p)
{
    return '+' + QString(p).remove(QRegularExpression(QStringLiteral("\\D")));
}

QString randomHex(int bytes)
{
    QByteArray b(bytes, 0);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32*>(b.data()), bytes / 4);
    return QString::fromLatin1(b.toHex());
}

// Категории каталога по словам в названии и описании: «Розовый сад, 11 роз в коробке» → розы, в коробке
QStringList categoriesByWords(const QString& text)
{
    static const QList<std::pair<QString, QString>> words {
        { QStringLiteral("роз"), QStringLiteral("rose") }, { QStringLiteral("пион"), QStringLiteral("peony") },
        { QStringLiteral("тюльпан"), QStringLiteral("tulip") }, { QStringLiteral("гербер"), QStringLiteral("gerbera") },
        { QStringLiteral("микс"), QStringLiteral("mix") }, { QStringLiteral("ассорти"), QStringLiteral("mix") },
        { QStringLiteral("коробк"), QStringLiteral("box") }, { QStringLiteral("корзин"), QStringLiteral("basket") },
    };
    QStringList out;
    static const QRegularExpression notLetters(QStringLiteral("[^\\p{L}]+"));
    for (const QString& token : text.toLower().split(notLetters, Qt::SkipEmptyParts))
        for (const auto& [word, category] : words)
            // «розовый» — цвет, а не роза
            if (token.startsWith(word) && !token.startsWith(QStringLiteral("розов")) && !out.contains(category))
                out << category;
    return out;
}

HttpResponse ok(const QJsonObject& json) { return { 200, json }; }
HttpResponse fail(int status, const QString& error) { return { status, { { "error", error } } }; }

}  // namespace

ShopServer::ShopServer(QObject* parent)
    : QObject(parent)
{
    // FLOWERBOX_DATA — другая папка данных (пробный магазин для проверки, настоящие данные не трогаются)
    m_dir = qEnvironmentVariable("FLOWERBOX_DATA", QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    QDir().mkpath(m_dir + "/flowers");
    QDir().mkpath(m_dir + "/photos");
    fb::setPhotoLocation(QUrl::fromLocalFile(m_dir + "/photos/").toString());
    // встроенные картинки — в ресурсах панели, свои цветы — в папке данных сервера
    fb::setSpriteLocations(QStringLiteral("qrc:/qt/qml/FlowerBoxServer/resources/flowers/"),
                           QUrl::fromLocalFile(m_dir + "/flowers/").toString(),
                           QStringLiteral("qrc:/qt/qml/FlowerBoxServer/resources/pack/"));
    load();
    setupRoutes();

    m_running = m_http.listen(kPort);
    addLog(m_running ? tr("Сервер запущен, порт %1").arg(kPort) : tr("Не удалось открыть порт %1: %2").arg(kPort).arg(m_http.errorString()));

    // Поиск: приложение шлёт «FLOWERBOX?» на всю сеть, сервер отвечает своим портом
    m_discovery = new QUdpSocket(this);
    if (m_discovery->bind(QHostAddress::AnyIPv4, 45454, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        connect(m_discovery, &QUdpSocket::readyRead, this, [this] {
            while (m_discovery->hasPendingDatagrams()) {
                QByteArray data(int(m_discovery->pendingDatagramSize()), 0);
                QHostAddress from;
                quint16 port = 0;
                m_discovery->readDatagram(data.data(), data.size(), &from, &port);
                if (data == "FLOWERBOX?")
                    m_discovery->writeDatagram("FLOWERBOX " + QByteArray::number(kPort), from, port);
            }
        });
    }

    connect(&m_bot, &TelegramBot::statusChanged, this, &ShopServer::botChanged);
    connect(&m_bot, &TelegramBot::message, this, &ShopServer::onBotMessage);
    m_botToken = QSettings().value("bot/token").toString();
    m_bot.start(m_botToken);
}

QStringList ShopServer::addresses() const
{
    QStringList out;
    for (const QHostAddress& a : QNetworkInterface::allAddresses())
        if (a.protocol() == QAbstractSocket::IPv4Protocol && !a.isLoopback() && !a.isLinkLocal())
            out << QStringLiteral("http://%1:%2").arg(a.toString()).arg(kPort);
    return out;
}

void ShopServer::addLog(const QString& line)
{
    m_log.prepend(QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss  ")) + line);
    if (m_log.size() > 100)
        m_log.removeLast();
    emit logChanged();
}

void ShopServer::setBotToken(const QString& token)
{
    m_botToken = token.trimmed();
    QSettings().setValue("bot/token", m_botToken);
    m_bot.start(m_botToken);
    emit botChanged();
}

// ---------- хранение ----------

void ShopServer::load()
{
    QFile cf(m_dir + "/catalog.json");
    if (cf.open(QIODevice::ReadOnly))
        for (const QJsonValue& v : QJsonDocument::fromJson(cf.readAll()).array())
            m_catalog << fb::productFromJson(v.toObject());
    // примерные букеты прошлых версий (из встроенных цветов) убираем: каталог собирает только флорист
    QSet<int> removed;
    for (const fb::Product& p : m_catalog)
        m_nextProduct = std::max(m_nextProduct, p.id + 1);
    m_catalog.removeIf([&](const fb::Product& p) {
        const bool sample = !fb::isShopBouquet(p);
        if (sample)
            removed.insert(p.id);
        return sample;
    });
    if (!removed.isEmpty())
        saveCatalog();

    QFile f(m_dir + "/db.json");
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonObject db = QJsonDocument::fromJson(f.readAll()).object();
    m_nextOrder = db.value("nextOrder").toInt(m_nextOrder);
    m_nextId = db.value("nextId").toInt(m_nextId);
    // номера букетов не повторяются: у старого и нового букета не смешаются отзывы и избранное
    m_nextProduct = std::max(m_nextProduct, db.value("nextProduct").toInt());
    m_nextFlower = std::max(m_nextFlower, db.value("nextFlower").toInt());
    for (const QJsonValue& v : db.value("orders").toArray()) {
        const QJsonObject o = v.toObject();
        m_orders << Order { o["number"].toInt(), o["client"].toString(), o["phone"].toString(), o["status"].toInt(),
                            qint64(o["created"].toDouble()), qint64(o["deliverAt"].toDouble()), o["total"].toDouble(),
                            o["slot"].toString(), o["recipient"].toString(), o["address"].toString(), o["note"].toString(),
                            o["payment"].toString(), o["items"].toArray(), o["recipientPhone"].toString() };
    }
    const QJsonObject chats = db.value("chats").toObject();
    for (auto it = chats.begin(); it != chats.end(); ++it) {
        const QJsonObject c = it.value().toObject();
        Chat chat { c["name"].toString(), {}, c["unread"].toInt() };
        for (const QJsonValue& m : c["messages"].toArray())
            chat.messages << Message { m["id"].toInt(), m["from"].toString(), m["text"].toString(), qint64(m["time"].toDouble()) };
        m_chats.insert(it.key(), chat);
    }
    const QJsonObject reviews = db.value("reviews").toObject();
    for (auto it = reviews.begin(); it != reviews.end(); ++it)
        for (const QJsonValue& v : it.value().toArray()) {
            const QJsonObject r = v.toObject();
            m_reviews[it.key().toInt()] << Review { r["id"].toInt(), r["author"].toString(), r["stars"].toInt(), r["photo"].toBool(),
                                                    r["helpful"].toInt(), qint64(r["time"].toDouble()), r["text"].toString(),
                                                    r["answer"].toString(), r["client"].toString() };
        }
    // примерные отзывы прошлой версии (у них нет автора-устройства) не настоящие — убираем
    for (auto& list : m_reviews)
        list.removeIf([](const Review& r) { return r.client.isEmpty(); });
    for (int id : removed)
        m_reviews.remove(id);
    const QJsonObject users = db.value("users").toObject();
    for (auto it = users.begin(); it != users.end(); ++it)
    {
        const QJsonObject u = it.value().toObject();
        m_users.insert(it.key(), User { u["name"].toString(), qint64(u["chatId"].toDouble()), u["salt"].toString(), u["hash"].toString() });
    }
    const QJsonObject sessions = db.value("sessions").toObject();
    for (auto it = sessions.begin(); it != sessions.end(); ++it) {
        // раньше вход хранился просто номером и не истекал — таким даём полный срок с этого запуска
        const QJsonObject s = it.value().toObject();
        const Session session = it.value().isString() ? Session { it.value().toString(), now() + kSessionDays * 86400000LL }
                                                      : Session { s["phone"].toString(), qint64(s["expires"].toDouble()) };
        if (session.expires > now())
            m_sessions.insert(it.key(), session);
    }
    for (const QJsonValue& v : db.value("hidden").toArray())
        if (!removed.contains(v.toInt()))
            m_hidden.insert(v.toInt());
    if (db.contains("builder"))
        m_builder = fb::builderSettingsFromJson(db.value("builder").toObject());
    if (db.contains("shop"))
        m_shop = fb::shopInfoFromJson(db.value("shop").toObject());
    // цветы, добавленные до мозаики, получают цвет точки по своему фото
    bool colored = false;
    for (QList<fb::FlowerKind>* list : { &m_builder.custom, &m_builder.flowers })
        for (fb::FlowerKind& k : *list)
            if (k.color.isEmpty()) {
                k.color = fb::headColor(QImage(m_dir + "/flowers/" + k.id + ".png"), k.green);
                colored |= !k.color.isEmpty();
            }
    if (!removed.isEmpty() || colored)
        save();
    // у цветов, добавленных до квадратных фото, фото бутона делается из вырезанной картинки
    for (const fb::FlowerKind& k : m_builder.custom) {
        const QString thumb = m_dir + "/flowers/" + k.id + "_t.jpg";
        if (QFile::exists(thumb))
            continue;
        QString error;
        const fb::FlowerPictures pictures = fb::makeFlowerPictures(QImage(m_dir + "/flowers/" + k.id + ".png"), false, fb::kDefaultTolerance, &error);
        if (!pictures.thumb.isNull())
            pictures.thumb.save(thumb, "JPG", 90);
    }
}

void ShopServer::save()
{
    QJsonArray orders;
    for (const Order& o : m_orders)
        orders << QJsonObject { { "number", o.number }, { "client", o.client }, { "phone", o.phone }, { "status", o.status },
                                { "created", double(o.created) }, { "deliverAt", double(o.deliverAt) }, { "total", o.total },
                                { "slot", o.slot }, { "recipient", o.recipient }, { "address", o.address }, { "note", o.note },
                                { "payment", o.payment }, { "items", o.items }, { "recipientPhone", o.recipientPhone } };
    QJsonObject chats;
    for (auto it = m_chats.cbegin(); it != m_chats.cend(); ++it) {
        QJsonArray msgs;
        for (const Message& m : it->messages)
            msgs << QJsonObject { { "id", m.id }, { "from", m.from }, { "text", m.text }, { "time", double(m.time) } };
        chats.insert(it.key(), QJsonObject { { "name", it->name }, { "unread", it->unread }, { "messages", msgs } });
    }
    QJsonObject reviews;
    for (auto it = m_reviews.cbegin(); it != m_reviews.cend(); ++it) {
        QJsonArray list;
        for (const Review& r : *it)
            list << QJsonObject { { "id", r.id }, { "author", r.author }, { "stars", r.stars }, { "photo", r.photo },
                                  { "helpful", r.helpful }, { "time", double(r.time) }, { "text", r.text },
                                  { "answer", r.answer }, { "client", r.client } };
        reviews.insert(QString::number(it.key()), list);
    }
    QJsonObject users;
    for (auto it = m_users.cbegin(); it != m_users.cend(); ++it)
        users.insert(it.key(), QJsonObject { { "name", it->name }, { "chatId", double(it->chatId) }, { "salt", it->salt }, { "hash", it->hash } });
    QJsonObject sessions;
    for (auto it = m_sessions.cbegin(); it != m_sessions.cend(); ++it)
        sessions.insert(it.key(), QJsonObject { { "phone", it->phone }, { "expires", double(it->expires) } });
    QJsonArray hidden;
    for (int id : m_hidden)
        hidden << id;

    backup();
    writeFile(m_dir + "/db.json", QJsonDocument(QJsonObject { { "nextOrder", m_nextOrder }, { "nextId", m_nextId }, { "nextProduct", m_nextProduct }, { "nextFlower", m_nextFlower }, { "orders", orders },
                                            { "chats", chats }, { "reviews", reviews }, { "users", users },
                                            { "sessions", sessions }, { "hidden", hidden }, { "builder", m_builder.toJson() },
                                            { "shop", m_shop.toJson() } }).toJson());
}

void ShopServer::saveCatalog()
{
    QJsonArray list;
    for (const fb::Product& p : m_catalog)
        list << fb::productToJson(p);
    writeFile(m_dir + "/catalog.json", QJsonDocument(list).toJson());
}

// Запись через временный файл: если компьютер выключится посреди записи, прежний файл останется целым
bool ShopServer::writeFile(const QString& path, const QByteArray& data)
{
    QSaveFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(data) == data.size() && f.commit();
}

// Раз в день перед первой записью прежняя база копируется в backups; хранится kBackups последних копий
void ShopServer::backup()
{
    const QString day = QDate::currentDate().toString(QStringLiteral("yyyyMMdd"));
    if (day == m_backupDay)
        return;
    m_backupDay = day;
    QDir dir(m_dir + "/backups");
    QDir().mkpath(dir.path());
    for (const QString& name : { QStringLiteral("db"), QStringLiteral("catalog") }) {
        const QString copy = dir.filePath(name + '_' + day + QStringLiteral(".json"));
        if (!QFile::exists(copy))
            QFile::copy(m_dir + '/' + name + QStringLiteral(".json"), copy);
        QStringList old = dir.entryList({ name + QStringLiteral("_*.json") }, QDir::Files, QDir::Name);
        while (old.size() > kBackups)
            dir.remove(old.takeFirst());
    }
}

// ---------- API для приложения ----------

QString ShopServer::userOf(const HttpRequest& req) const
{
    QByteArray auth = req.headers.value("authorization");
    if (auth.startsWith("Bearer "))
        auth = auth.mid(7);
    const Session s = m_sessions.value(QString::fromLatin1(auth));
    return s.expires > now() ? s.phone : QString();
}

QString ShopServer::checkOrder(const QJsonObject& b, QJsonArray* items, double* total) const
{
    if (b["client"].toString().isEmpty() || b["items"].toArray().isEmpty())
        return tr("Пустой заказ");
    if (b["items"].toArray().size() > 50)
        return tr("Слишком много букетов в одном заказе");
    // те же правила, что в форме приложения
    if (const QString e = fb::check::name(b["recipient"].toString()); !e.isEmpty())
        return tr("Получатель: ") + e.toLower();
    const QString recipientPhone = b["recipientPhone"].toString();
    if (!recipientPhone.isEmpty() && fb::check::normalizedPhone(recipientPhone).isEmpty())
        return tr("Неверный телефон получателя");
    const QString address = b["address"].toString().trimmed();
    if (address.isEmpty() || address.size() > 150)
        return tr("Укажите адрес доставки");
    const QString slot = b["slot"].toString().trimmed();
    if (slot.isEmpty() || slot.size() > 40)
        return tr("Выберите время доставки");
    // интервал должен быть из тех, что магазин предлагает сейчас; четверть часа запаса — на заполнение формы
    const QDateTime time = QDateTime::currentDateTime();
    const QStringList offered = fb::deliverySlots(m_shop, time) + fb::deliverySlots(m_shop, time.addSecs(-15 * 60));
    if (!offered.contains(slot, Qt::CaseInsensitive))
        return tr("На это время доставка уже недоступна — выберите другое");
    if (!fb::check::optional(b["note"].toString(), 200).isEmpty() || b["payment"].toString().size() > 40)
        return tr("Слишком длинный текст");

    int goods = 0;
    if (const QString e = priceItems(b["items"].toArray(), items, &goods); !e.isEmpty())
        return e;
    const fb::CartTotals totals = fb::cartTotals(goods, fb::promoPercent(b["promo"].toString()));
    *total = totals.totalCents / 100.0;
    // покупатель видел другую сумму (цена изменилась, пока букет лежал в корзине) — заказ не принимаем молча
    if (qAbs(b["total"].toDouble() - *total) > 0.005)
        return tr("Цены изменились — проверьте корзину и оформите заказ ещё раз");
    return {};
}

// Цены строк заказа по каталогу и настройкам магазина: присланные покупателем цены не учитываются.
// items — проверенные строки с ценой магазина, goods — сумма товаров в BYN.
QString ShopServer::priceItems(const QJsonArray& in_, QJsonArray* items, int* goodsOut) const
{
    int goods = 0;
    for (const QJsonValue& v : in_) {
        const QJsonObject in = v.toObject();
        const int quantity = in["quantity"].toInt();
        const int productId = in["productId"].toInt(-1);
        const QString title = in["title"].toString().left(60);
        if (quantity < 1 || quantity > fb::kMaxQuantity)
            return tr("Неверное количество");
        int price = -1;
        if (productId >= 0) {
            const auto p = std::find_if(m_catalog.begin(), m_catalog.end(), [&](const fb::Product& x) { return x.id == productId; });
            if (p == m_catalog.end() || m_hidden.contains(productId))
                return tr("Букет «%1» больше не продаётся — уберите его из корзины").arg(title);
            QStringList extras;
            for (const QJsonValue& e : in["extras"].toArray())
                extras << e.toString();
            price = fb::productPrice(*p, in["size"].toString(QStringLiteral("M")), extras);
        } else {
            price = fb::bouquetPrice(m_builder, fb::recipeFromJson(in["bouquet"].toObject()));
        }
        if (price < 0)
            return tr("Состав букета «%1» изменился — соберите его заново").arg(title);
        goods += price * quantity;
        QJsonObject out { { "title", title }, { "details", in["details"].toString().left(300) }, { "price", price },
                          { "quantity", quantity }, { "productId", productId } };
        if (productId < 0) {
            out.insert("bouquet", in["bouquet"].toObject());
        } else {
            // размер и дополнения хранятся в заказе: по ним флорист собирает букет
            out.insert("size", in["size"].toString(QStringLiteral("M")));
            out.insert("extras", in["extras"].toArray());
        }
        items->append(out);
    }
    *goodsOut = goods;
    return {};
}

QJsonObject ShopServer::publicOrder(const Order& o) const
{
    const int left = o.status == 2 ? std::max<qint64>(1, (o.deliverAt - now() + 59999) / 60000) : 0;
    return { { "number", o.number }, { "status", o.status }, { "statusName", kStatus.value(o.status) },
             { "created", double(o.created) }, { "total", o.total }, { "slot", o.slot }, { "recipient", o.recipient },
             { "address", o.address }, { "items", o.items }, { "minutesLeft", left },
             { "deliveryMinutes", m_shop.deliveryMinutes } };
}

// То, что о магазине знает приложение: контакты, часы работы и интервалы доставки на сейчас
QJsonObject ShopServer::publicShop() const
{
    return { { "name", m_shop.name }, { "phone", m_shop.phone }, { "address", m_shop.address },
             { "hours", fb::workingHours(m_shop) }, { "deliveryMinutes", m_shop.deliveryMinutes },
             { "slots", QJsonArray::fromStringList(fb::deliverySlots(m_shop, QDateTime::currentDateTime())) } };
}

QVariantMap ShopServer::shop() const
{
    return m_shop.toJson().toVariantMap();
}

QString ShopServer::setShop(const QVariantMap& form)
{
    fb::ShopInfo info { form.value("name").toString().trimmed(), form.value("phone").toString().trimmed(),
                        form.value("address").toString().trimmed(), form.value("openHour").toInt(), form.value("closeHour").toInt(),
                        form.value("deliveryMinutes").toInt(), form.value("prepareMinutes").toInt() };
    if (const QString e = fb::checkShopInfo(info); !e.isEmpty())
        return e;
    m_shop = info;
    save();
    emit shopChanged();
    addLog(tr("Настройки магазина сохранены: %1, доставка %2").arg(m_shop.name, fb::workingHours(m_shop)));
    return {};
}

QJsonObject ShopServer::reviewJson(const Review& r) const
{
    return { { "id", r.id }, { "author", r.author }, { "stars", r.stars }, { "photo", r.photo }, { "helpful", r.helpful },
             { "time", double(r.time) }, { "text", r.text }, { "answer", r.answer }, { "client", r.client } };
}

void ShopServer::setupRoutes()
{
    m_http.route("GET", "/api/ping", [this](const HttpRequest&) {
        return ok({ { "ok", true }, { "name", "FlowerBox" }, { "telegram", m_bot.active() } });
    });

    m_http.route("GET", "/api/catalog", [this](const HttpRequest&) {
        QJsonArray list;
        for (const fb::Product& p : m_catalog) {
            if (m_hidden.contains(p.id))
                continue;
            // размеры с ценами — чтобы сайт не повторял правила расчёта
            QJsonObject o = withRating(p);
            QJsonArray sizes;
            for (const fb::SizeOption& s : fb::sizeOptions(p))
                sizes << QJsonObject { { "id", s.id }, { "note", s.note }, { "price", s.price } };
            o.insert("sizes", sizes);
            list << o;
        }
        QJsonArray extras;
        for (const fb::Extra& e : fb::extras())
            extras << QJsonObject { { "id", e.id }, { "name", e.name }, { "price", e.price } };
        return ok({ { "products", list }, { "extras", extras } });
    });

    // Сумма корзины по ценам магазина: строки с ценой, скидка по промокоду, доставка, итог.
    // Сайт показывает эти числа и отправляет total в заказе.
    m_http.route("POST", "/api/quote", [this](const HttpRequest& req) {
        QJsonArray items;
        int goods = 0;
        if (req.body["items"].toArray().size() > 50)
            return fail(400, tr("Слишком много букетов в одном заказе"));
        if (const QString e = priceItems(req.body["items"].toArray(), &items, &goods); !e.isEmpty())
            return fail(409, e);
        const QString promo = req.body["promo"].toString();
        const int percent = fb::promoPercent(promo);
        const fb::CartTotals t = fb::cartTotals(goods, percent);
        return ok({ { "items", items }, { "goods", t.goods }, { "discount", t.discountCents / 100.0 }, { "delivery", t.delivery },
                    { "total", t.totalCents / 100.0 }, { "toFreeDelivery", t.toFreeDelivery }, { "promoPercent", percent },
                    { "promoError", !promo.trimmed().isEmpty() && percent == 0 ? tr("Такого промокода нет") : QString() } });
    });

    // фото своих цветов флориста: /api/flowers/custom_3.png
    m_http.routePrefix("GET", "/api/flowers/", [this](const HttpRequest& req) {
        // custom_3.png — вырезанный цветок, custom_3_t.jpg — квадратное фото бутона
        static const QRegularExpression safe(QStringLiteral("^custom_\\d+(\\.png|_t\\.jpg)$"));
        const QString file = req.path.mid(QStringLiteral("/api/flowers/").size());
        QFile f(m_dir + "/flowers/" + file);
        if (!safe.match(file).hasMatch() || !f.open(QIODevice::ReadOnly))
            return fail(404, tr("Нет такой картинки"));
        HttpResponse r;
        r.raw = f.readAll();
        r.contentType = file.endsWith(QLatin1String(".png")) ? "image/png" : "image/jpeg";
        return r;
    });

    // настоящие фото букетов: /api/photos/product_3_17.jpg
    m_http.routePrefix("GET", "/api/photos/", [this](const HttpRequest& req) {
        static const QRegularExpression safe(QStringLiteral("^product_\\d+_\\d+\\.jpg$"));
        const QString file = req.path.mid(QStringLiteral("/api/photos/").size());
        QFile f(m_dir + "/photos/" + file);
        if (!safe.match(file).hasMatch() || !f.open(QIODevice::ReadOnly))
            return fail(404, tr("Нет такой картинки"));
        HttpResponse r;
        r.raw = f.readAll();
        r.contentType = "image/jpeg";
        return r;
    });

    // цветы, цены и упаковки конструктора — их выбирает флорист в панели
    m_http.route("GET", "/api/builder", [this](const HttpRequest&) { return ok(m_builder.toJson()); });

    // Вход, шаг 1: код. Если Telegram уже привязан к номеру — код уходит сразу,
    // иначе приложение открывает ссылку на бота, и код приходит после «Start». Без бота код возвращается в ответе.
    m_http.route("POST", "/api/auth/start", [this](const HttpRequest& req) {
        const QString phone = normPhone(req.body["phone"].toString());
        if (phone.size() < 10)
            return fail(400, tr("Неверный номер"));
        // без бота код некуда отправить; отдавать его в ответе нельзя — так вошёл бы любой, кто знает номер
        if (!m_bot.active() && !m_demoCodes)
            return fail(400, tr("Вход по коду пока недоступен — войдите по паролю"));
        if (now() - m_codes.value(phone).sent < kCodeEverySeconds * 1000)
            return fail(429, tr("Код уже отправлен — новый можно запросить через полминуты"));
        const QString code = QString::number(QRandomGenerator::system()->bounded(1000, 10000));
        m_codes.insert(phone, { code, now() + kCodeMinutes * 60000, 0, now() });
        if (!m_bot.active()) {
            addLog(tr("Код для %1: %2 (режим проверки)").arg(phone, code));
            return ok({ { "mode", "demo" }, { "code", code } });
        }
        if (m_users.value(phone).chatId) {
            m_bot.send(m_users[phone].chatId, tr("🌸 Ваш код для входа в FlowerBox: <b>%1</b>").arg(code));
            addLog(tr("Код для %1 отправлен в Telegram").arg(phone));
            return ok({ { "mode", "sent" } });
        }
        const QString token = randomHex(8);
        m_links.insert(token, phone);
        return ok({ { "mode", "link" }, { "link", QStringLiteral("https://t.me/%1?start=%2").arg(m_bot.name(), token) } });
    });

    // Вход, шаг 2: проверка кода, выдача токена
    m_http.route("POST", "/api/auth/verify", [this](const HttpRequest& req) {
        const QString phone = normPhone(req.body["phone"].toString());
        auto c = m_codes.find(phone);
        if (c == m_codes.end() || c->expires < now())
            return fail(400, tr("Код устарел, запросите новый"));
        if (++c->tries > 5)
            return fail(429, tr("Слишком много попыток, запросите новый код"));
        if (c->code != req.body["code"].toString())
            return fail(400, tr("Неверный код"));
        m_codes.erase(c);
        if (!m_users.contains(phone))
            m_users.insert(phone, {});
        addLog(tr("Вход по коду: %1").arg(phone));
        return ok(session(phone));
    });

    // Регистрация: имя, телефон, пароль (не короче 6 символов). Пароль хранится только как хеш.
    m_http.route("POST", "/api/auth/register", [this](const HttpRequest& req) {
        const QString phone = fb::check::normalizedPhone(req.body["phone"].toString());
        const QString name = req.body["name"].toString().trimmed();
        const QString password = req.body["password"].toString();
        // те же правила, что в приложении
        for (const QString& err : { fb::check::name(name), fb::check::phone(req.body["phone"].toString()), fb::check::password(password) })
            if (!err.isEmpty())
                return fail(400, err);
        if (!m_users.value(phone).hash.isEmpty())
            return fail(400, tr("Этот номер уже зарегистрирован — войдите"));
        User& u = m_users[phone];
        u.name = name;
        u.salt = randomHex(16);
        u.hash = passwordHash(password, u.salt);
        addLog(tr("Новый клиент: %1, %2").arg(name, phone));
        emit usersChanged();
        return ok(session(phone));
    });

    m_http.route("POST", "/api/auth/login", [this](const HttpRequest& req) {
        const QString phone = normPhone(req.body["phone"].toString());
        const User u = m_users.value(phone);
        // подбор пароля: после kLoginTries ошибок вход по номеру закрывается на время
        Attempts& a = m_loginFails[phone];
        if (a.blockedUntil > now())
            return fail(429, tr("Слишком много попыток — попробуйте через %1 мин").arg((a.blockedUntil - now() + 59999) / 60000));
        // одна и та же ошибка для чужого номера и неверного пароля: по ней нельзя узнать, кто зарегистрирован
        if (u.hash.isEmpty() || passwordHash(req.body["password"].toString(), u.salt) != u.hash) {
            if (++a.fails >= kLoginTries) {
                a = { 0, now() + kLoginBlockMinutes * 60000 };
                addLog(tr("Вход для %1 закрыт на %2 мин: много неверных паролей").arg(phone).arg(kLoginBlockMinutes));
            }
            return fail(400, tr("Неверный номер или пароль"));
        }
        m_loginFails.remove(phone);
        addLog(tr("Вход: %1").arg(phone));
        return ok(session(phone));
    });

    // кто вошёл по этому токену — приложение проверяет сохранённый вход при запуске
    m_http.route("GET", "/api/auth/me", [this](const HttpRequest& req) {
        const QString phone = userOf(req);
        if (phone.isEmpty())
            return fail(401, tr("Вход устарел"));
        // приложением пользуются — срок входа отсчитывается заново
        m_sessions[QString::fromLatin1(req.headers.value("authorization").mid(7))].expires = now() + kSessionDays * 86400000LL;
        save();
        return ok({ { "phone", phone }, { "name", m_users.value(phone).name } });
    });

    // удаление аккаунта: стираются имя, хеш пароля, Telegram и все входы; заказы остаются без номера
    m_http.route("POST", "/api/auth/delete", [this](const HttpRequest& req) {
        const QString phone = userOf(req);
        if (phone.isEmpty())
            return fail(401, tr("Вход устарел"));
        m_users.remove(phone);
        m_codes.remove(phone);
        for (auto it = m_sessions.begin(); it != m_sessions.end();)
            it = it->phone == phone ? m_sessions.erase(it) : std::next(it);
        for (Order& o : m_orders)
            if (o.phone == phone)
                o.phone.clear();
        save();
        addLog(tr("Аккаунт удалён по просьбе клиента"));
        emit usersChanged();
        return ok({ { "ok", true } });
    });

    m_http.route("POST", "/api/auth/logout", [this](const HttpRequest& req) {
        QByteArray auth = req.headers.value("authorization");
        m_sessions.remove(QString::fromLatin1(auth.mid(7)));
        save();
        return ok({ { "ok", true } });
    });

    m_http.route("POST", "/api/orders", [this](const HttpRequest& req) {
        const QJsonObject b = req.body;
        QJsonArray items;
        double total = 0;
        if (const QString e = checkOrder(b, &items, &total); !e.isEmpty())
            return fail(e.startsWith(tr("Цены изменились")) || e.startsWith(tr("На это время")) ? 409 : 400, e);
        Order o { m_nextOrder++, b["client"].toString().left(64), userOf(req), 0, now(), 0, total,
                  b["slot"].toString().trimmed(), b["recipient"].toString().trimmed(), b["address"].toString().trimmed(),
                  b["note"].toString().trimmed(), b["payment"].toString(), items,
                  fb::check::normalizedPhone(b["recipientPhone"].toString()) };
        m_orders << o;
        save();
        addLog(tr("Новый заказ № %1 на %2 BYN").arg(o.number).arg(o.total));
        emit ordersChanged();
        return ok(publicOrder(o));
    });

    // название, телефон, часы работы и интервалы доставки, которые магазин предлагает сейчас
    m_http.route("GET", "/api/shop", [this](const HttpRequest&) { return ok(publicShop()); });

    // Отмена заказа покупателем: только пока флорист не собрал букет
    m_http.route("POST", "/api/orders/cancel", [this](const HttpRequest& req) {
        const int number = req.body["number"].toInt();
        const QString client = req.body["client"].toString();
        const QString phone = userOf(req);
        for (Order& o : m_orders) {
            if (o.number != number)
                continue;
            // отменить может только тот, кто оформил: с того же телефона или под тем же входом
            if (client.isEmpty() || (o.client != client && (phone.isEmpty() || o.phone != phone)))
                break;
            if (o.status == kCancelled)
                return ok(publicOrder(o));
            if (o.status != 0)
                return fail(409, tr("Букет уже собран — отменить заказ может только магазин. Напишите или позвоните нам"));
            changeStatus(o, kCancelled);
            return ok(publicOrder(o));
        }
        return fail(404, tr("Заказ не найден"));
    });

    m_http.route("GET", "/api/orders", [this](const HttpRequest& req) {
        const QString client = req.query.queryItemValue("client");
        const QString phone = userOf(req);
        QJsonArray list;
        for (const Order& o : m_orders)
            if (o.client == client || (!phone.isEmpty() && o.phone == phone))
                list << publicOrder(o);
        return ok({ { "orders", list } });
    });

    // Чат: приложение раз в несколько секунд забирает сообщения новее after
    m_http.route("GET", "/api/chat", [this](const HttpRequest& req) {
        const int after = req.query.queryItemValue("after").toInt();
        QJsonArray list;
        for (const Message& m : m_chats.value(req.query.queryItemValue("client")).messages)
            if (m.id > after)
                list << QJsonObject { { "id", m.id }, { "from", m.from }, { "text", m.text }, { "time", double(m.time) } };
        return ok({ { "messages", list } });
    });

    m_http.route("POST", "/api/chat", [this](const HttpRequest& req) {
        const QString client = req.body["client"].toString();
        const QString text = req.body["text"].toString().trimmed().left(1000);
        if (client.isEmpty() || text.isEmpty())
            return fail(400, tr("Пустое сообщение"));
        Chat& chat = m_chats[client];
        if (!req.body["name"].toString().isEmpty())
            chat.name = req.body["name"].toString().left(60);
        const Message m { m_nextId++, QStringLiteral("client"), text, now() };
        chat.messages << m;
        ++chat.unread;
        save();
        addLog(tr("Сообщение от %1").arg(chat.name.isEmpty() ? client.left(6) : chat.name));
        emit chatsChanged();
        return ok({ { "message", QJsonObject { { "id", m.id }, { "from", m.from }, { "text", m.text }, { "time", double(m.time) } } } });
    });

    m_http.route("GET", "/api/reviews", [this](const HttpRequest& req) {
        QList<Review> list = m_reviews.value(req.query.queryItemValue("product").toInt());
        std::sort(list.begin(), list.end(), [](const Review& a, const Review& b) { return a.time > b.time; });
        QJsonArray out;
        for (const Review& r : list)
            out << reviewJson(r);
        return ok({ { "reviews", out } });
    });

    m_http.route("POST", "/api/reviews", [this](const HttpRequest& req) {
        const int product = req.body["product"].toInt(-1);
        const QString text = req.body["text"].toString().trimmed().left(2000);
        const bool known = std::any_of(m_catalog.begin(), m_catalog.end(), [&](const fb::Product& p) { return p.id == product; });
        const QString client = req.body["client"].toString().left(64);
        if (!fb::check::review(text).isEmpty() || !known || client.isEmpty())
            return fail(400, tr("Пустой отзыв"));
        const QString author = req.body["author"].toString().left(40);
        const Review r { m_nextId++, author.isEmpty() ? tr("Покупатель") : author, std::clamp(req.body["stars"].toInt(5), 1, 5),
                         false, 0, now(), text, {}, client };
        // один отзыв на букет от одного покупателя: новый заменяет прежний, оценку нельзя «накрутить»
        m_reviews[product].removeIf([&](const Review& old) { return old.client == client; });
        m_reviews[product] << r;
        save();
        addLog(tr("Новый отзыв: %1 ★").arg(r.stars));
        emit reviewsChanged();
        return ok({ { "review", reviewJson(r) } });
    });

    // Сайт магазина: всё, что не /api, — файлы страницы. Регистрируется последним: у /api свои обработчики.
    m_http.routePrefix("GET", "/", [this](const HttpRequest& req) {
        if (req.path.startsWith(QLatin1String("/api/")))
            return fail(404, tr("Не найдено"));
        return webFile(req.path);
    });
}

HttpResponse ShopServer::webFile(const QString& path) const
{
    static const QHash<QString, QByteArray> types {
        { "html", "text/html; charset=utf-8" }, { "css", "text/css; charset=utf-8" }, { "js", "text/javascript; charset=utf-8" },
        { "svg", "image/svg+xml" }, { "png", "image/png" }, { "jpg", "image/jpeg" }, { "webp", "image/webp" },
        { "ico", "image/x-icon" }, { "json", "application/json; charset=utf-8" },
    };
    // только простые имена в папке сайта: без «..», без скрытых файлов
    static const QRegularExpression safe(QStringLiteral("^(/[A-Za-z0-9_-]+)*/[A-Za-z0-9_-]+\\.[a-z0-9]+$"));
    const QString file = path == QLatin1String("/") ? QStringLiteral("/index.html") : path;
    const QByteArray type = types.value(file.section('.', -1));
    // FLOWERBOX_WEB — папка с файлами сайта (правка без пересборки); иначе сайт встроен в программу
    const QString dir = qEnvironmentVariable("FLOWERBOX_WEB", QStringLiteral(":/web"));
    QFile f(dir + file);
    if (!safe.match(file).hasMatch() || type.isEmpty() || !f.open(QIODevice::ReadOnly))
        return fail(404, tr("Не найдено"));
    HttpResponse r;
    r.raw = f.readAll();
    r.contentType = type;
    return r;
}

void ShopServer::onBotMessage(qint64 chatId, const QString& text, const QString& firstName)
{
    // /start <токен> — человек пришёл по ссылке из приложения: привязываем Telegram к номеру и шлём код
    static const QRegularExpression startRe(QStringLiteral("^/start\\s+(\\w+)"));
    const QRegularExpressionMatch m = startRe.match(text);
    if (m.hasMatch() && m_links.contains(m.captured(1))) {
        const QString phone = m_links.take(m.captured(1));
        User& u = m_users[phone];
        u.chatId = chatId;
        if (u.name.isEmpty())
            u.name = firstName;
        save();
        const Code c = m_codes.value(phone);
        if (c.expires > now())
            m_bot.send(chatId, tr("🌸 Ваш код для входа в FlowerBox: <b>%1</b>\nНикому его не сообщайте.").arg(c.code));
        else
            m_bot.send(chatId, tr("Код устарел — запросите новый в приложении."));
        addLog(tr("Telegram привязан к %1").arg(phone));
        return;
    }
    m_bot.send(chatId, tr("Здравствуйте! Это бот FlowerBox 💐\nЧтобы войти, введите номер телефона в приложении и нажмите «Получить код»."));
}

// ---------- панель флориста ----------

QVariantList ShopServer::orders() const
{
    QVariantList list;
    for (auto it = m_orders.crbegin(); it != m_orders.crend(); ++it) {
        QVariantMap o = publicOrder(*it).toVariantMap();
        o.insert("note", it->note);
        o.insert("payment", it->payment);
        o.insert("phone", it->phone);
        o.insert("recipientPhone", it->recipientPhone);
        list << o;
    }
    return list;
}

QVariantList ShopServer::chats() const
{
    QList<QString> keys = m_chats.keys();
    // сверху — чаты с самыми свежими сообщениями
    std::sort(keys.begin(), keys.end(), [this](const QString& a, const QString& b) {
        const auto last = [this](const QString& k) { const auto& ms = m_chats[k].messages; return ms.isEmpty() ? 0 : ms.last().time; };
        return last(a) > last(b);
    });
    QVariantList list;
    for (const QString& k : keys) {
        const Chat& c = m_chats[k];
        QVariantList msgs;
        for (const Message& m : c.messages)
            msgs << QVariantMap { { "id", m.id }, { "from", m.from }, { "text", m.text }, { "time", double(m.time) } };
        list << QVariantMap { { "client", k }, { "name", c.name.isEmpty() ? tr("Клиент ") + k.left(6) : c.name },
                              { "unread", c.unread }, { "messages", msgs } };
    }
    return list;
}

int ShopServer::unread() const
{
    int n = 0;
    for (const Chat& c : m_chats)
        n += c.unread;
    return n;
}

QVariantList ShopServer::reviews() const
{
    QVariantList list;
    for (auto it = m_reviews.cbegin(); it != m_reviews.cend(); ++it) {
        const auto p = std::find_if(m_catalog.cbegin(), m_catalog.cend(), [&](const fb::Product& x) { return x.id == it.key(); });
        for (const Review& r : *it) {
            QVariantMap m = reviewJson(r).toVariantMap();
            m.insert("product", it.key());
            m.insert("productName", p == m_catalog.cend() ? QString() : p->name);
            list << m;
        }
    }
    std::sort(list.begin(), list.end(), [](const QVariant& a, const QVariant& b) {
        return a.toMap().value("time").toDouble() > b.toMap().value("time").toDouble();
    });
    return list;
}

QVariantList ShopServer::products() const
{
    QVariantList list;
    for (const fb::Product& p : m_catalog) {
        QVariantMap m = withRating(p).toVariantMap();
        m.insert("hidden", m_hidden.contains(p.id));
        m.insert("preview", fb::productPreview(p));
        list << m;
    }
    return list;
}

void ShopServer::setStatus(int number, int status)
{
    for (Order& o : m_orders) {
        if (o.number == number) {
            changeStatus(o, status);
            return;
        }
    }
}

void ShopServer::changeStatus(Order& o, int status)
{
    o.status = std::clamp(status, 0, kCancelled);
    if (o.status == 2)
        o.deliverAt = now() + m_shop.deliveryMinutes * 60000LL;
    save();
    emit ordersChanged();
    addLog(tr("Заказ № %1: %2").arg(o.number).arg(kStatus.value(o.status)));
    // у вошедшего клиента статус приходит и в Telegram
    if (!o.phone.isEmpty() && m_users.value(o.phone).chatId && m_bot.active())
        m_bot.send(m_users[o.phone].chatId, tr("💐 Заказ № %1: %2").arg(o.number).arg(kStatus.value(o.status).toLower())
                                                + (o.status == 2 ? tr(", курьер будет примерно через %1 мин.").arg(m_shop.deliveryMinutes) : QString()));
}

QString ShopServer::editProduct(int id, const QVariantMap& form)
{
    const QString name = form.value("name").toString().trimmed();
    if (const QString e = fb::check::title(name, 40); !e.isEmpty())
        return QStringLiteral("Название: ") + e.toLower();
    if (std::any_of(m_catalog.begin(), m_catalog.end(),
                    [&](const fb::Product& p) { return p.id != id && p.name.compare(name, Qt::CaseInsensitive) == 0; }))
        return QStringLiteral("Букет с таким названием уже есть");
    const QString details = form.value("details").toString().trimmed();
    if (details.isEmpty())
        return QStringLiteral("Напишите короткое описание букета");
    if (const QString e = fb::check::optional(details, 60); !e.isEmpty())
        return QStringLiteral("Описание: ") + e.toLower();
    const QString priceText = form.value("price").toString();
    if (const QString e = fb::check::price(priceText, 1, 99999); !e.isEmpty())
        return e;
    const int price = priceText.trimmed().toInt();
    const QString oldText = form.value("oldPrice").toString().trimmed();
    int oldPrice = 0;
    if (!oldText.isEmpty() && oldText != QLatin1String("0")) {
        if (!fb::check::price(oldText, price + 1, 99999).isEmpty())
            return QStringLiteral("Старая цена должна быть больше новой");
        oldPrice = oldText.toInt();
    }
    QStringList occasions;
    for (const QVariant& o : form.value("occasions").toList())
        if (QStringList { "bday", "march", "date", "sorry", "wed" }.contains(o.toString()))
            occasions << o.toString();
    for (fb::Product& p : m_catalog) {
        if (p.id != id)
            continue;
        // новое фото, если его выбрали в форме
        const QString photoUrl = form.value("photoUrl").toString();
        if (!photoUrl.isEmpty()) {
            QString file;
            if (const QString e = savePhoto(id, photoUrl, &file); !e.isEmpty())
                return e;
            if (!p.photo.isEmpty())
                QFile::remove(m_dir + "/photos/" + p.photo);
            p.photo = file;
            save();   // счётчик имён фото
        }
        p.name = name;
        p.details = details;
        p.occasions = occasions;
        p.price = price;
        p.oldPrice = oldPrice;
        p.today = form.value("today", p.today).toBool();
        p.home = form.value("home", p.home).toBool();
        if (p.heads.isEmpty())
            p.categories = categoriesByWords(name + ' ' + details);
        // метку «скидка» ставит старая цена, вручную выбираются только «хит» и «новинка»
        const QString tag = form.value("tag").toString();
        p.tag = tag == QLatin1String("hit") || tag == QLatin1String("new") ? tag
                : p.oldPrice > p.price ? QStringLiteral("sale") : QString();
        saveCatalog();
        emit catalogChanged();
        emit reviewsChanged();   // в отзывах показано название букета
        addLog(tr("Изменён букет «%1»").arg(name));
        return {};
    }
    return QStringLiteral("Букет не найден");
}

QString ShopServer::deleteProduct(int id)
{
    const auto p = std::find_if(m_catalog.begin(), m_catalog.end(), [&](const fb::Product& x) { return x.id == id; });
    if (p == m_catalog.end())
        return QStringLiteral("Букет не найден");
    // сначала букет снимают с продажи («Удалить»), и только потом его можно стереть
    if (!m_hidden.contains(id))
        return QStringLiteral("Сначала удалите букет из каталога");
    const QString name = p->name;
    if (!p->photo.isEmpty())
        QFile::remove(m_dir + "/photos/" + p->photo);
    m_catalog.erase(p);
    m_hidden.remove(id);
    m_reviews.remove(id);
    saveCatalog();
    save();
    emit catalogChanged();
    emit reviewsChanged();
    addLog(tr("Букет «%1» стёрт насовсем").arg(name));
    return {};
}

void ShopServer::reply(const QString& client, const QString& text)
{
    if (!m_chats.contains(client) || text.trimmed().isEmpty())
        return;
    Chat& c = m_chats[client];
    c.messages << Message { m_nextId++, QStringLiteral("florist"), text.trimmed(), now() };
    c.unread = 0;
    save();
    emit chatsChanged();
}

void ShopServer::markRead(const QString& client)
{
    if (!m_chats.contains(client) || m_chats[client].unread == 0)
        return;
    m_chats[client].unread = 0;
    save();
    emit chatsChanged();
}

void ShopServer::answerReview(int product, int id, const QString& answer)
{
    for (Review& r : m_reviews[product])
        if (r.id == id)
            r.answer = answer.trimmed();
    save();
    emit reviewsChanged();
}

void ShopServer::deleteReview(int product, int id)
{
    m_reviews[product].removeIf([id](const Review& r) { return r.id == id; });
    save();
    emit reviewsChanged();
}

QJsonObject ShopServer::withRating(const fb::Product& p) const
{
    // оценка и число отзывов — только по настоящим отзывам покупателей
    QJsonObject o = fb::productToJson(p);
    const QList<Review> list = m_reviews.value(p.id);
    double sum = 0;
    for (const Review& r : list)
        sum += r.stars;
    o["reviews"] = int(list.size());
    o["rating"] = list.isEmpty() ? 0.0 : qRound(sum / list.size() * 10) / 10.0;
    return o;
}

QJsonObject ShopServer::session(const QString& phone)
{
    const QString token = randomHex(16);
    m_sessions.insert(token, { phone, now() + kSessionDays * 86400000LL });
    save();
    emit usersChanged();
    return { { "token", token }, { "phone", phone }, { "name", m_users.value(phone).name } };
}

QString ShopServer::passwordHash(const QString& password, const QString& salt)
{
    return QString::fromLatin1(QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, password.toUtf8(),
                                                                  salt.toLatin1(), 20000, 32).toHex());
}

QVariantList ShopServer::users() const
{
    QVariantList list;
    for (auto it = m_users.cbegin(); it != m_users.cend(); ++it) {
        const int orders = int(std::count_if(m_orders.begin(), m_orders.end(), [&](const Order& o) { return o.phone == it.key(); }));
        list << QVariantMap { { "phone", it.key() }, { "name", it->name }, { "telegram", it->chatId != 0 },
                              { "password", !it->hash.isEmpty() }, { "orders", orders } };
    }
    return list;
}

void ShopServer::setProductHidden(int id, bool hidden)
{
    if (hidden)
        m_hidden.insert(id);
    else
        m_hidden.remove(id);
    save();
    emit catalogChanged();
    const auto p = std::find_if(m_catalog.begin(), m_catalog.end(), [&](const fb::Product& x) { return x.id == id; });
    addLog((hidden ? tr("Удалён букет «%1»") : tr("Возвращён букет «%1»")).arg(p == m_catalog.end() ? QString::number(id) : p->name));
}

void ShopServer::setProductHome(int id, bool home)
{
    for (fb::Product& p : m_catalog)
        if (p.id == id)
            p.home = home;
    saveCatalog();
    emit catalogChanged();
}

void ShopServer::setFlowerEnabled(const QString& id, bool enabled)
{
    QJsonObject j = m_builder.toJson();
    QJsonArray list = j["flowers"].toArray();
    for (int i = 0; i < list.size(); ++i) {
        QJsonObject f = list[i].toObject();
        if (f["id"].toString() == id) {
            f["enabled"] = enabled;
            list[i] = f;
        }
    }
    j["flowers"] = list;
    m_builder = fb::builderSettingsFromJson(j);
    save();
    emit builderChanged();
}

void ShopServer::setFlowerPrice(const QString& id, int price)
{
    for (QList<fb::FlowerKind>* list : { &m_builder.flowers, &m_builder.custom })
        for (fb::FlowerKind& f : *list)
            if (f.id == id)
                f.price = std::clamp(price, 1, 999);
    save();
    emit builderChanged();
}

void ShopServer::setPackEnabled(const QString& id, bool enabled)
{
    QStringList packs;
    for (const QString& p : fb::kAllPacks)
        if (p == id ? enabled : m_builder.packs.contains(p))
            packs << p;
    // хотя бы одна упаковка остаётся в продаже
    if (packs.isEmpty())
        return;
    m_builder.packs = packs;
    save();
    emit builderChanged();
}

void ShopServer::setColorEnabled(int index, bool enabled)
{
    if (index < 0 || index >= m_builder.colors.size())
        return;
    m_builder.colors[index] = enabled;
    if (!m_builder.colors.contains(true))
        m_builder.colors[index] = true;
    save();
    emit builderChanged();
}

QVariantMap ShopServer::previewFlower(const QString& photoUrl, bool removeBackground, int tolerance)
{
    QString error;
    const fb::FlowerPictures pictures = fb::makeFlowerPictures(QImage(QUrl(photoUrl).toLocalFile()), removeBackground, tolerance, &error);
    if (pictures.sprite.isNull())
        return { { "error", error } };
    // новое имя на каждый показ: иначе окно возьмёт прежнюю картинку из памяти
    QDir dir(m_dir + "/preview");
    dir.removeRecursively();
    QDir().mkpath(dir.path());
    const QString n = QString::number(++m_previewCount);
    pictures.sprite.save(dir.filePath("sprite_" + n + ".png"));
    pictures.thumb.save(dir.filePath("thumb_" + n + ".jpg"), "JPG", 90);
    return { { "error", QString() }, { "sprite", QUrl::fromLocalFile(dir.filePath("sprite_" + n + ".png")).toString() },
             { "thumb", QUrl::fromLocalFile(dir.filePath("thumb_" + n + ".jpg")).toString() } };
}

QString ShopServer::savePhoto(int productId, const QString& photoUrl, QString* file)
{
    QString error;
    const QImage photo = fb::makeProductPhoto(QImage(QUrl(photoUrl).toLocalFile()), &error);
    if (photo.isNull())
        return error;
    // новое имя при каждой замене: приложение скачает новое фото, а не покажет старое
    *file = QStringLiteral("product_%1_%2.jpg").arg(productId).arg(m_nextId++);
    if (!photo.save(m_dir + "/photos/" + *file, "JPG", 90))
        return QStringLiteral("Не удалось сохранить фото");
    return {};
}

QString ShopServer::setProductPhoto(int id, const QString& photoUrl)
{
    for (fb::Product& p : m_catalog) {
        if (p.id != id)
            continue;
        QString file;
        if (const QString e = savePhoto(id, photoUrl, &file); !e.isEmpty())
            return e;
        if (!p.photo.isEmpty())
            QFile::remove(m_dir + "/photos/" + p.photo);
        p.photo = file;
        saveCatalog();
        save();
        emit catalogChanged();
        addLog(tr("Новое фото букета «%1»").arg(p.name));
        return {};
    }
    return QStringLiteral("Букет не найден");
}

QString ShopServer::addFlower(const QString& name, const QString& price, bool green, const QString& photoUrl, bool removeBackground, int tolerance)
{
    const QString n = name.trimmed();
    if (const QString e = fb::check::title(n, 30); !e.isEmpty())
        return QStringLiteral("Название: ") + e.toLower();
    if (n.size() < 2)
        return QStringLiteral("Название слишком короткое");
    if (std::any_of(m_builder.custom.begin(), m_builder.custom.end(),
                    [&](const fb::FlowerKind& k) { return k.name.compare(n, Qt::CaseInsensitive) == 0; }))
        return QStringLiteral("Цветок с таким названием уже есть");
    if (const QString e = fb::check::price(price, 1, 999); !e.isEmpty())
        return e;
    if (photoUrl.isEmpty())
        return QStringLiteral("Выберите фото цветка");

    QString error;
    const fb::FlowerPictures pictures = fb::makeFlowerPictures(QImage(QUrl(photoUrl).toLocalFile()), removeBackground, tolerance, &error);
    const QImage& sprite = pictures.sprite;
    if (sprite.isNull())
        return error;

    // номер не используется повторно: у покупателей могло остаться фото удалённого цветка
    for (const fb::FlowerKind& k : m_builder.custom)
        m_nextFlower = std::max(m_nextFlower, k.id.mid(7).toInt() + 1);
    const QString id = QStringLiteral("custom_%1").arg(m_nextFlower++);
    if (!sprite.save(m_dir + "/flowers/" + id + ".png") || !pictures.thumb.save(m_dir + "/flowers/" + id + "_t.jpg", "JPG", 90))
        return QStringLiteral("Не удалось сохранить картинку");

    const QString lower = n.toLower();
    const fb::FlowerKind k { id, n, price.trimmed().toInt(), green, lower, lower, lower, true, fb::headColor(sprite, green) };
    m_builder.custom << k;
    m_builder.flowers << k;
    save();
    emit builderChanged();
    addLog(tr("Добавлен цветок «%1»").arg(n));
    return {};
}

QString ShopServer::deleteFlower(const QString& id)
{
    if (!fb::isCustomFlower(id))
        return QStringLiteral("Встроенный цветок можно только снять с продажи");
    // цветок нельзя удалить, пока из него собран букет в каталоге
    for (const fb::Product& p : m_catalog) {
        if (m_hidden.contains(p.id))
            continue;
        for (const QList<fb::StemGroup>* g : { &p.heads, &p.greens })
            for (const fb::StemGroup& s : *g)
                if (s.sprite == id)
                    return QStringLiteral("Цветок есть в букете «%1» — сначала удалите букет").arg(p.name);
    }
    m_builder.custom.removeIf([&](const fb::FlowerKind& k) { return k.id == id; });
    m_builder.flowers.removeIf([&](const fb::FlowerKind& k) { return k.id == id; });
    QFile::remove(m_dir + "/flowers/" + id + ".png");
    QFile::remove(m_dir + "/flowers/" + id + "_t.jpg");
    save();
    emit builderChanged();
    return {};
}

QVariantMap ShopServer::previewFor(const QVariantList& flowers, const QString& pack, int color) const
{
    QList<fb::StemGroup> heads, greens;
    for (const QVariant& v : flowers) {
        const QVariantMap f = v.toMap();
        const fb::FlowerKind* k = m_builder.kind(f.value("sprite").toString());
        const int n = f.value("count").toInt();
        if (k && n > 0)
            (k->green ? greens : heads) << fb::StemGroup { k->id, n };
    }
    return fb::previewSpec(heads, greens, QStringLiteral("mix"), pack, color, 0);
}

QString ShopServer::addProduct(const QVariantMap& form)
{
    const QString name = form.value("name").toString().trimmed();
    if (const QString e = fb::check::title(name, 40); !e.isEmpty())
        return QStringLiteral("Название: ") + e.toLower();
    if (std::any_of(m_catalog.begin(), m_catalog.end(), [&](const fb::Product& p) { return p.name.compare(name, Qt::CaseInsensitive) == 0; }))
        return QStringLiteral("Букет с таким названием уже есть");
    const QString priceText = form.value("price").toString();
    if (const QString e = fb::check::price(priceText); !e.isEmpty())
        return e;
    const int price = priceText.trimmed().toInt();
    const QString oldText = form.value("oldPrice").toString().trimmed();
    int oldPrice = 0;
    if (!oldText.isEmpty()) {
        if (const QString e = fb::check::price(oldText, price + 1, 99999); !e.isEmpty())
            return QStringLiteral("Старая цена должна быть больше новой");
        oldPrice = oldText.toInt();
    }
    const QString details = form.value("details").toString().trimmed();
    if (const QString e = fb::check::optional(details, 60); !e.isEmpty())
        return QStringLiteral("Описание: ") + e.toLower();

    QList<fb::StemGroup> heads, greens;
    QStringList composition, categories;
    int stems = 0;
    for (const QVariant& v : form.value("flowers").toList()) {
        const QVariantMap f = v.toMap();
        const fb::FlowerKind* k = m_builder.kind(f.value("sprite").toString());
        const int n = f.value("count").toInt();
        if (!k || n <= 0)
            continue;
        stems += n;
        (k->green ? greens : heads) << fb::StemGroup { k->id, n };
        composition << (k->green ? k->name : QStringLiteral("%1 × %2").arg(k->name).arg(n));
        // категория каталога — по названию цветка: «Роза алая» попадёт в «Розы»
        if (!k->green) {
            static const QList<std::pair<QString, QString>> words {
                { QStringLiteral("роз"), QStringLiteral("rose") }, { QStringLiteral("пион"), QStringLiteral("peony") },
                { QStringLiteral("тюльпан"), QStringLiteral("tulip") }, { QStringLiteral("гербер"), QStringLiteral("gerbera") },
            };
            for (const auto& [word, cat] : words)
                if (k->name.toLower().contains(word) && !categories.contains(cat))
                    categories << cat;
        }
    }
    const QString photoUrl = form.value("photoUrl").toString();
    if (heads.isEmpty() && photoUrl.isEmpty())
        return QStringLiteral("Выберите фото букета");
    if (heads.isEmpty())
        greens.clear();   // букет только с фото: состава нет
    if (stems > 51)
        return QStringLiteral("Слишком много стеблей — не больше 51");
    if (heads.isEmpty() && details.isEmpty())
        return QStringLiteral("Напишите короткое описание букета");

    const QString pack = fb::kAllPacks.contains(form.value("pack").toString()) ? form.value("pack").toString() : QStringLiteral("paper");
    const int color = std::clamp(form.value("color").toInt(), 0, int(fb::packColors().size()) - 1);
    static const QHash<QString, QString> packNames { { "paper", QStringLiteral("бумага") }, { "basket", QStringLiteral("корзина") },
                                                     { "box", QStringLiteral("коробка") } };
    if (heads.isEmpty()) {
        composition.clear();
        // букет только с фото: категории — по словам в названии и описании
        categories = categoriesByWords(name + ' ' + details);
    } else
        composition << packNames.value(pack).left(1).toUpper() + packNames.value(pack).mid(1) + QStringLiteral(" · ") + fb::packColors()[color].adjective;
    if (heads.size() > 1)
        categories << QStringLiteral("mix");
    if (!heads.isEmpty() && pack != QLatin1String("paper"))
        categories << pack;

    QString tag = form.value("tag").toString();
    if (tag != QLatin1String("hit") && tag != QLatin1String("new"))
        tag = oldPrice > price ? QStringLiteral("sale") : QString();
    QStringList occasions;
    for (const QVariant& o : form.value("occasions").toList())
        if (QStringList { "bday", "march", "date", "sorry", "wed" }.contains(o.toString()))
            occasions << o.toString();

    const int id = m_nextProduct++;
    fb::Product p { id, name, price, oldPrice, categories, tag, form.value("today").toBool(), 0, 0, 0,
                    details.isEmpty() ? QStringLiteral("%1 %2 · %3").arg(stems).arg(fb::plural(stems, "стебель", "стебля", "стеблей"), packNames.value(pack)) : details,
                    QStringLiteral("#fff1f5"), QStringLiteral("#ffdbe6"), occasions, composition, heads, greens, pack, color,
                    form.value("home", true).toBool() };
    if (!photoUrl.isEmpty()) {
        if (const QString e = savePhoto(id, photoUrl, &p.photo); !e.isEmpty()) {
            --m_nextProduct;
            return e;
        }
    }
    m_catalog << p;
    saveCatalog();
    save();
    emit catalogChanged();
    addLog(tr("Добавлен букет «%1»").arg(name));
    return {};
}

void ShopServer::updateProduct(int id, int price, int oldPrice, bool today)
{
    for (fb::Product& p : m_catalog) {
        if (p.id != id)
            continue;
        p.price = std::max(1, price);
        p.oldPrice = std::max(0, oldPrice);
        p.today = today;
        saveCatalog();
        emit catalogChanged();
        addLog(tr("Цена «%1»: %2 BYN").arg(p.name).arg(p.price));
        return;
    }
}
