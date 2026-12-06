#include "server/HttpServer.h"

#include <QJsonDocument>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>

HttpServer::HttpServer(QObject* parent)
    : QObject(parent)
{
    connect(&m_server, &QTcpServer::newConnection, this, &HttpServer::onConnection);
}

void HttpServer::route(const QByteArray& method, const QString& path, Handler handler)
{
    m_routes.insert(QString::fromLatin1(method) + ' ' + path, std::move(handler));
}

void HttpServer::routePrefix(const QByteArray& method, const QString& prefix, Handler handler)
{
    m_prefixes << std::pair { QString::fromLatin1(method) + ' ' + prefix, std::move(handler) };
}

bool HttpServer::listen(quint16 port)
{
    return m_server.listen(QHostAddress::AnyIPv4, port);
}

void HttpServer::onConnection()
{
    while (QTcpSocket* socket = m_server.nextPendingConnection()) {
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            m_buffers.remove(socket);
            socket->deleteLater();
        });
        // соединение, которое молчит или тянет запрос по байту, не должно висеть вечно
        QTimer::singleShot(kTimeoutMs, socket, [socket] { socket->abort(); });
    }
}

void HttpServer::onReadyRead(QTcpSocket* socket)
{
    QByteArray& buf = m_buffers[socket];
    buf += socket->readAll();
    if (buf.size() > kMaxRequest) {
        reply(socket, { 413, { { "error", tr("Слишком большой запрос") } } });
        return;
    }

    // ждём конца заголовков, затем всё тело по Content-Length
    const int headerEnd = buf.indexOf("\r\n\r\n");
    if (headerEnd < 0)
        return;
    const QList<QByteArray> lines = buf.left(headerEnd).split('\n');
    HttpRequest req;
    const QList<QByteArray> first = lines.value(0).trimmed().split(' ');
    if (first.size() < 2) {
        reply(socket, { 400, { { "error", tr("Неверный запрос") } } });
        return;
    }
    for (int i = 1; i < lines.size(); ++i) {
        const int colon = lines[i].indexOf(':');
        if (colon > 0)
            req.headers.insert(lines[i].left(colon).trimmed().toLower(), lines[i].mid(colon + 1).trimmed());
    }
    const int length = req.headers.value("content-length").toInt();
    if (length < 0 || length > kMaxRequest) {
        reply(socket, { 400, { { "error", tr("Неверный запрос") } } });
        return;
    }
    if (buf.size() < headerEnd + 4 + length)
        return;

    req.method = first[0];
    const QUrl url(QString::fromUtf8(first[1]));
    req.path = url.path();
    req.query = QUrlQuery(url);
    const QByteArray body = buf.mid(headerEnd + 4, length);
    if (!body.isEmpty())
        req.body = QJsonDocument::fromJson(body).object();

    if (req.method == "OPTIONS") {
        reply(socket, { 204, {} });
        return;
    }
    const QString key = QString::fromLatin1(req.method) + ' ' + req.path;
    const auto handler = m_routes.constFind(key);
    if (handler != m_routes.cend()) {
        reply(socket, (*handler)(req));
        return;
    }
    for (const auto& [prefix, h] : m_prefixes) {
        if (key.startsWith(prefix)) {
            reply(socket, h(req));
            return;
        }
    }
    reply(socket, { 404, { { "error", tr("Не найдено") } } });
}

void HttpServer::reply(QTcpSocket* socket, const HttpResponse& response)
{
    static const QHash<int, QByteArray> reasons { { 200, "OK" }, { 204, "No Content" }, { 400, "Bad Request" },
                                                  { 401, "Unauthorized" }, { 404, "Not Found" }, { 413, "Payload Too Large" },
                                                  { 429, "Too Many Requests" } };
    const bool raw = !response.raw.isEmpty();
    const QByteArray body = raw ? response.raw : response.status == 204 ? QByteArray() : QJsonDocument(response.json).toJson(QJsonDocument::Compact);
    QByteArray out = "HTTP/1.1 " + QByteArray::number(response.status) + ' ' + reasons.value(response.status, "Error") + "\r\n";
    out += "Content-Type: " + (raw ? response.contentType : QByteArray("application/json; charset=utf-8")) + "\r\n";
    out += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    out += "Access-Control-Allow-Origin: *\r\n";
    out += "Access-Control-Allow-Headers: Content-Type, Authorization\r\n";
    out += "Connection: close\r\n\r\n";
    socket->write(out + body);
    socket->disconnectFromHost();
    m_buffers.remove(socket);
}
