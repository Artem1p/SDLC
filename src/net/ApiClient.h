#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QUdpSocket;

// Связь с сервером FlowerBox по HTTP (JSON). Сервер ищется в локальной сети широковещательным
// UDP-запросом, адрес можно задать и вручную. Без сервера приложение работает в автономном режиме.
class ApiClient : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Создаётся магазином")

    Q_PROPERTY(QString serverUrl READ serverUrl WRITE setServerUrl NOTIFY serverChanged)
    Q_PROPERTY(bool online READ online NOTIFY onlineChanged)
    Q_PROPERTY(bool searching READ searching NOTIFY searchingChanged)
    Q_PROPERTY(bool telegram READ telegram NOTIFY onlineChanged)

public:
    // ok — сервер ответил успешно; при ошибке в data лежит поле error с текстом для пользователя
    using Callback = std::function<void(bool ok, const QJsonObject& data)>;

    explicit ApiClient(QObject* parent = nullptr);

    QString serverUrl() const { return m_url; }
    void setServerUrl(const QString& url);
    bool online() const { return m_online; }
    bool searching() const { return m_searching; }
    bool telegram() const { return m_telegram; }

    QString clientId() const { return m_clientId; }   // постоянный номер этой установки приложения
    void setToken(const QString& token);
    QString token() const { return m_token; }

    void get(const QString& path, Callback done);
    // файл целиком (картинка своего цветка); ok — сервер ответил 200
    void download(const QString& path, std::function<void(bool ok, const QByteArray& data)> done);
    void post(const QString& path, const QJsonObject& body, Callback done);

    // проверить сохранённый адрес, а если не отвечает — искать сервер в сети
    Q_INVOKABLE void reconnect();
    Q_INVOKABLE void discover();

    static constexpr quint16 kDiscoveryPort = 45454;

signals:
    void serverChanged();
    void onlineChanged();
    void searchingChanged();
    void connected();

private:
    void send(QNetworkReply* reply, Callback done);
    void ping(const QString& url, std::function<void(bool)> done);
    void setOnline(bool online);
    void setSearching(bool searching);
    void onDatagram();

    QNetworkAccessManager m_net;
    QUdpSocket* m_udp = nullptr;
    QTimer m_retry;        // пока сервера нет, повторяем поиск
    QString m_url;
    QString m_token;
    QString m_clientId;
    bool m_online = false;
    bool m_searching = false;
    bool m_telegram = false;
};
