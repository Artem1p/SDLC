#include "server/TelegramBot.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QTimer>

TelegramBot::TelegramBot(QObject* parent)
    : QObject(parent)
{
    m_status = tr("не настроен");
}

void TelegramBot::setStatus(const QString& s)
{
    m_status = s;
    emit statusChanged();
}

void TelegramBot::start(const QString& token)
{
    ++m_generation;
    m_token = token.trimmed();
    m_name.clear();
    if (m_token.isEmpty()) {
        setStatus(tr("не настроен"));
        return;
    }
    setStatus(tr("подключается…"));
    // getMe проверяет токен и сообщает имя бота для ссылки t.me/<имя>
    const int gen = m_generation;
    call(QStringLiteral("getMe"), {}, [this, gen](const QJsonObject& r) {
        if (gen != m_generation)
            return;
        if (!r.value("ok").toBool()) {
            setStatus(tr("ошибка: ") + r.value("description").toString(tr("нет связи с Telegram")));
            return;
        }
        m_name = r.value("result").toObject().value("username").toString();
        setStatus(tr("работает: @") + m_name);
        poll();
    });
}

void TelegramBot::call(const QString& method, const QJsonObject& body, std::function<void(const QJsonObject&)> done, int timeoutMs)
{
    QNetworkRequest req(QUrl(QStringLiteral("https://api.telegram.org/bot%1/%2").arg(m_token, method)));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setTransferTimeout(timeoutMs);
    QNetworkReply* reply = m_net.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        reply->deleteLater();
        if (done)
            done(QJsonDocument::fromJson(reply->readAll()).object());
    });
}

void TelegramBot::poll()
{
    const int gen = m_generation;
    call(QStringLiteral("getUpdates"), { { "offset", m_offset }, { "timeout", 25 } }, [this, gen](const QJsonObject& r) {
        if (gen != m_generation)
            return;
        if (!r.value("ok").toBool()) {
            // нет сети — пробуем снова через 5 секунд
            QTimer::singleShot(5000, this, [this, gen] { if (gen == m_generation) poll(); });
            return;
        }
        for (const QJsonValue& v : r.value("result").toArray()) {
            const QJsonObject u = v.toObject();
            m_offset = qint64(u.value("update_id").toDouble()) + 1;
            const QJsonObject m = u.value("message").toObject();
            if (m.contains("text"))
                emit message(qint64(m.value("chat").toObject().value("id").toDouble()), m.value("text").toString().trimmed(),
                             m.value("from").toObject().value("first_name").toString());
        }
        poll();
    }, 35000);
}

void TelegramBot::send(qint64 chatId, const QString& html)
{
    if (m_token.isEmpty())
        return;
    call(QStringLiteral("sendMessage"), { { "chat_id", chatId }, { "text", html }, { "parse_mode", "HTML" } }, nullptr);
}
