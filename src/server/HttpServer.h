#pragma once

#include <QHash>
#include <QList>
#include <QJsonObject>
#include <QObject>
#include <QTcpServer>
#include <QUrlQuery>

#include <functional>

class QTcpSocket;

// Запрос: метод, путь, параметры, заголовки (имена в нижнем регистре) и тело JSON
struct HttpRequest {
    QByteArray method;
    QString path;
    QUrlQuery query;
    QHash<QByteArray, QByteArray> headers;
    QJsonObject body;
};

struct HttpResponse {
    int status = 200;
    QJsonObject json;
    QByteArray raw;            // если задано — отдаётся вместо JSON (картинка)
    QByteArray contentType;
};

// Небольшой HTTP/1.1-сервер на QTcpServer: принимает запрос, вызывает обработчик по «МЕТОД путь»,
// отвечает JSON и закрывает соединение. Для API приложения этого достаточно.
class HttpServer : public QObject {
    Q_OBJECT

public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;

    explicit HttpServer(QObject* parent = nullptr);

    void route(const QByteArray& method, const QString& path, Handler handler);
    // обработчик для всех путей, начинающихся с prefix (например, /api/flowers/)
    void routePrefix(const QByteArray& method, const QString& prefix, Handler handler);
    bool listen(quint16 port);
    quint16 port() const { return m_server.serverPort(); }
    QString errorString() const { return m_server.errorString(); }

    static constexpr int kMaxRequest = 1 << 20;   // 1 МБ — больше приложению не нужно
    static constexpr int kTimeoutMs = 15000;      // дольше запрос и ответ не занимают

private:
    void onConnection();
    void onReadyRead(QTcpSocket* socket);
    void reply(QTcpSocket* socket, const HttpResponse& response);

    QTcpServer m_server;
    QHash<QString, Handler> m_routes;
    QList<std::pair<QString, Handler>> m_prefixes;
    QHash<QTcpSocket*, QByteArray> m_buffers;
};
