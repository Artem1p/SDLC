#include "net/ApiClient.h"

#include <QJsonDocument>
#include <QNetworkInterface>
#include <QNetworkReply>
#include <QSettings>
#include <QUdpSocket>
#include <QUuid>

ApiClient::ApiClient(QObject* parent)
    : QObject(parent)
{
    QSettings s;
    m_clientId = s.value("server/client").toString();
    if (m_clientId.isEmpty()) {
        m_clientId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        s.setValue("server/client", m_clientId);
    }
    m_token = s.value("server/token").toString();
    // на ПК сервер обычно на этом же компьютере, на телефоне его находит поиск по сети
#ifdef Q_OS_ANDROID
    m_url = s.value("server/url").toString();
#else
    m_url = s.value("server/url", QStringLiteral("http://localhost:8080")).toString();
#endif

    m_retry.setInterval(10000);
    connect(&m_retry, &QTimer::timeout, this, &ApiClient::reconnect);
}

void ApiClient::setServerUrl(const QString& url)
{
    QString u = url.trimmed();
    if (!u.isEmpty() && !u.startsWith(QLatin1String("http")))
        u.prepend(QStringLiteral("http://"));
    while (u.endsWith('/'))
        u.chop(1);
    if (u == m_url)
        return;
    m_url = u;
    QSettings().setValue("server/url", m_url);
    emit serverChanged();
}

void ApiClient::setToken(const QString& token)
{
    m_token = token;
    QSettings().setValue("server/token", token);
}

void ApiClient::setOnline(bool online)
{
    if (online)
        m_retry.stop();
    else if (!m_retry.isActive())
        m_retry.start();
    if (online == m_online)
        return;
    m_online = online;
    emit onlineChanged();
    if (online)
        emit connected();
}

void ApiClient::setSearching(bool searching)
{
    if (searching == m_searching)
        return;
    m_searching = searching;
    emit searchingChanged();
}

void ApiClient::get(const QString& path, Callback done)
{
    QNetworkRequest req(QUrl(m_url + path));
    req.setTransferTimeout(6000);
    if (!m_token.isEmpty())
        req.setRawHeader("Authorization", "Bearer " + m_token.toUtf8());
    send(m_net.get(req), std::move(done));
}

void ApiClient::download(const QString& path, std::function<void(bool, const QByteArray&)> done)
{
    QNetworkRequest req(QUrl(m_url + path));
    req.setTransferTimeout(15000);
    QNetworkReply* reply = m_net.get(req);
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        done(status == 200, reply->readAll());
    });
}

void ApiClient::post(const QString& path, const QJsonObject& body, Callback done)
{
    QNetworkRequest req(QUrl(m_url + path));
    req.setTransferTimeout(6000);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    if (!m_token.isEmpty())
        req.setRawHeader("Authorization", "Bearer " + m_token.toUtf8());
    send(m_net.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact)), std::move(done));
}

void ApiClient::send(QNetworkReply* reply, Callback done)
{
    connect(reply, &QNetworkReply::finished, this, [this, reply, done] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject data = QJsonDocument::fromJson(reply->readAll()).object();
        if (status == 0) {
            // сервер не ответил вовсе — переходим в автономный режим и ищем его снова
            setOnline(false);
            if (done)
                done(false, { { "error", tr("Нет связи с сервером") } });
            return;
        }
        if (done)
            done(status >= 200 && status < 300, data);
    });
}

void ApiClient::ping(const QString& url, std::function<void(bool)> done)
{
    QNetworkRequest req(QUrl(url + QStringLiteral("/api/ping")));
    req.setTransferTimeout(3000);
    QNetworkReply* reply = m_net.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done] {
        reply->deleteLater();
        const QJsonObject data = QJsonDocument::fromJson(reply->readAll()).object();
        const bool ok = data.value("name").toString() == QLatin1String("FlowerBox");
        if (ok)
            m_telegram = data.value("telegram").toBool();
        done(ok);
    });
}

void ApiClient::reconnect()
{
    if (m_url.isEmpty()) {
        discover();
        return;
    }
    ping(m_url, [this](bool ok) {
        if (!ok) {
            setOnline(false);
            discover();
        } else if (m_online)
            emit connected();   // уже на связи — просто обновить данные
        else
            setOnline(true);
    });
}

void ApiClient::discover()
{
    if (!m_udp) {
        m_udp = new QUdpSocket(this);
        m_udp->bind(QHostAddress::AnyIPv4, 0);
        connect(m_udp, &QUdpSocket::readyRead, this, &ApiClient::onDatagram);
    }
    setSearching(true);
    // «Кто здесь сервер FlowerBox?» — на общий широковещательный адрес и на адрес каждой сети
    const QByteArray ask("FLOWERBOX?");
    m_udp->writeDatagram(ask, QHostAddress::Broadcast, kDiscoveryPort);
    for (const QNetworkInterface& iface : QNetworkInterface::allInterfaces())
        for (const QNetworkAddressEntry& e : iface.addressEntries())
            if (!e.broadcast().isNull())
                m_udp->writeDatagram(ask, e.broadcast(), kDiscoveryPort);
    QTimer::singleShot(3000, this, [this] {
        setSearching(false);
        if (!m_online && !m_retry.isActive())
            m_retry.start();
    });
}

void ApiClient::onDatagram()
{
    while (m_udp->hasPendingDatagrams()) {
        QByteArray data(int(m_udp->pendingDatagramSize()), 0);
        QHostAddress from;
        m_udp->readDatagram(data.data(), data.size(), &from);
        if (!data.startsWith("FLOWERBOX ") || m_online)
            continue;
        const QString url = QStringLiteral("http://%1:%2").arg(QHostAddress(from.toIPv4Address()).toString(), QString::fromUtf8(data.mid(10)));
        ping(url, [this, url](bool ok) {
            if (!ok || m_online)
                return;
            setServerUrl(url);
            setSearching(false);
            setOnline(true);
        });
    }
}
