#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QUrlQuery>
#include <functional>

class ApiClient : public QObject {
    Q_OBJECT
public:
    using Callback = std::function<void(bool ok, const QJsonValue& data, const QString& message)>;

    explicit ApiClient(QObject* parent = nullptr);

    void setBaseUrl(const QString& url);
    QString baseUrl() const { return m_baseUrl; }

    void setToken(const QString& token);
    QString token() const { return m_token; }
    void clearToken() { m_token.clear(); }

    void get(const QString& route, const QUrlQuery& params, Callback cb);
    void get(const QString& route, Callback cb);
    void post(const QString& route, const QJsonObject& body, Callback cb);
    void put(const QString& route, const QJsonObject& body, Callback cb);
    void del(const QString& route, const QUrlQuery& params, Callback cb);

private:
    void send(const QByteArray& method, const QString& route, const QUrlQuery& params,
              const QJsonObject* body, Callback cb);

    QNetworkAccessManager m_nam;
    QString m_baseUrl = "http://localhost/club_api/index.php";
    QString m_token;
};
