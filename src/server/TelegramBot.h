#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>

#include <functional>

// Telegram-бот через Bot API: длинный опрос getUpdates (внешний адрес серверу не нужен) и отправка сообщений.
// Через него приходят коды входа и статусы заказов.
class TelegramBot : public QObject {
    Q_OBJECT

public:
    explicit TelegramBot(QObject* parent = nullptr);

    // пустой токен — бот выключен
    void start(const QString& token);
    bool active() const { return !m_token.isEmpty() && !m_name.isEmpty(); }
    QString name() const { return m_name; }       // имя бота без @, Telegram сообщает его сам
    QString status() const { return m_status; }
    void send(qint64 chatId, const QString& html);

signals:
    void message(qint64 chatId, const QString& text, const QString& firstName);
    void statusChanged();

private:
    void call(const QString& method, const QJsonObject& body, std::function<void(const QJsonObject&)> done, int timeoutMs = 10000);
    void poll();
    void setStatus(const QString& s);

    QNetworkAccessManager m_net;
    QString m_token;
    QString m_name;
    QString m_status;
    qint64 m_offset = 0;
    int m_generation = 0;   // смена токена останавливает старый цикл опроса
};
