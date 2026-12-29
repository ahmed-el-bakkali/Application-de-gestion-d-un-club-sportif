#include "declarations/ApiClient.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

ApiClient::ApiClient(QObject* parent)
    : QObject(parent)
{
    m_nam.setTransferTimeout(10000);
}

void ApiClient::setBaseUrl(const QString& url)
{
    m_baseUrl = url.trimmed();
}

void ApiClient::setToken(const QString& token)
{
    m_token = token;
}

void ApiClient::get(const QString& route, const QUrlQuery& params, Callback cb)
{
    send("GET", route, params, nullptr, std::move(cb));
}

void ApiClient::get(const QString& route, Callback cb)
{
    send("GET", route, QUrlQuery{}, nullptr, std::move(cb));
}

void ApiClient::post(const QString& route, const QJsonObject& body, Callback cb)
{
    send("POST", route, QUrlQuery{}, &body, std::move(cb));
}

void ApiClient::put(const QString& route, const QJsonObject& body, Callback cb)
{
    send("PUT", route, QUrlQuery{}, &body, std::move(cb));
}

void ApiClient::del(const QString& route, const QUrlQuery& params, Callback cb)
{
    send("DELETE", route, params, nullptr, std::move(cb));
}

void ApiClient::send(const QByteArray& method, const QString& route, const QUrlQuery& params,
                     const QJsonObject* body, Callback cb)
{
    QUrl url(m_baseUrl);
    QUrlQuery query = params;
    query.addQueryItem("route", route);
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!m_token.isEmpty()) {
        req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    }

    QByteArray payload;
    if (body) {
        payload = QJsonDocument(*body).toJson(QJsonDocument::Compact);
    }

    QNetworkReply* reply = nullptr;
    if (method == "GET") {
        reply = m_nam.get(req);
    } else if (method == "POST") {
        reply = m_nam.post(req, payload);
    } else if (method == "PUT") {
        reply = m_nam.put(req, payload);
    } else if (method == "DELETE") {
        reply = m_nam.sendCustomRequest(req, "DELETE");
    }

    if (!reply) {
        if (cb) cb(false, QJsonValue{}, "Requête HTTP invalide.");
        return;
    }

    connect(reply, &QNetworkReply::finished, this, [reply, cb = std::move(cb)]() {
        reply->deleteLater();
        const QByteArray raw = reply->readAll();
        QJsonParseError parseErr;
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseErr);

        if (parseErr.error == QJsonParseError::NoError && doc.isObject()) {
            const QJsonObject obj = doc.object();
            const bool apiOk = obj.value("ok").toBool(false);
            if (apiOk) {
                if (cb) cb(true, obj.value("data"), obj.value("message").toString());
            } else {
                const QString err = obj.value("error").toString("Erreur serveur.");
                if (cb) cb(false, QJsonValue{}, err);
            }
            return;
        }

        if (reply->error() != QNetworkReply::NoError) {
            QString msg = "Impossible de joindre le serveur (" + reply->errorString() + ").\n"
                          "Vérifiez que le service est démarré et accessible.";
            if (cb) cb(false, QJsonValue{}, msg);
            return;
        }

        if (cb) cb(false, QJsonValue{}, "Réponse invalide du serveur.");
    });
}
