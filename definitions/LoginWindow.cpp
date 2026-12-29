#include "declarations/LoginWindow.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QPixmap roundedLogo(const QString& path, int size, int radius) {
    QPixmap src(path);
    if (src.isNull()) return {};
    QPixmap scaled = src.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    QPixmap out(size, size);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    QPainterPath clip;
    clip.addRoundedRect(0, 0, size, size, radius, radius);
    p.setClipPath(clip);
    p.drawPixmap(0, 0, scaled);
    return out;
}

} // namespace

LoginWindow::LoginWindow(ApiClient* api, QWidget* parent)
    : QDialog(parent)
    , m_api(api)
{
    setWindowTitle("Club Sportif - Connexion");
    setWindowIcon(QIcon(":/assets/logo_rooster.png"));
    setFixedSize(440, 490);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(24, 24, 24, 24);
    outer->addStretch();

    auto* card = new QFrame(this);
    card->setObjectName("loginCard");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(14);

    // Rooster logo
    auto* logo = new QLabel(card);
    logo->setAlignment(Qt::AlignCenter);
    logo->setFixedSize(96, 96);
    const QPixmap pm = roundedLogo(":/assets/logo_rooster.png", 96, 20);
    if (!pm.isNull()) {
        logo->setPixmap(pm);
    }
    logo->setStyleSheet("border: 2px solid #2563eb; border-radius: 20px; background-color: #0b1220;");
    auto* logoRow = new QHBoxLayout();
    logoRow->addStretch();
    logoRow->addWidget(logo);
    logoRow->addStretch();
    layout->addLayout(logoRow);

    auto* title = new QLabel("Club Sportif", card);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 24px; font-weight: 800; color: #f8fafc;");
    layout->addWidget(title);

    auto* subtitle = new QLabel("Espace sécurisé : Admin, Employé & Membre", card);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setObjectName("mutedLabel");
    layout->addWidget(subtitle);

    layout->addSpacing(4);

    // Error banner
    m_lblError = new QLabel(card);
    m_lblError->setObjectName("errorBanner");
    m_lblError->setWordWrap(true);
    m_lblError->setVisible(false);
    layout->addWidget(m_lblError);

    // Username
    auto* lblUser = new QLabel("Identifiant ou email", card);
    lblUser->setStyleSheet("font-weight: 600; color: #cbd5e1;");
    layout->addWidget(lblUser);

    m_txtUsername = new QLineEdit(card);
    m_txtUsername->setPlaceholderText("Nom d'utilisateur ou email");
    m_txtUsername->setMinimumHeight(40);
    layout->addWidget(m_txtUsername);

    // Password
    auto* lblPass = new QLabel("Mot de passe", card);
    lblPass->setStyleSheet("font-weight: 600; color: #cbd5e1;");
    layout->addWidget(lblPass);

    auto* passRow = new QHBoxLayout();
    passRow->setSpacing(6);
    m_txtPassword = new QLineEdit(card);
    m_txtPassword->setPlaceholderText("Mot de passe");
    m_txtPassword->setEchoMode(QLineEdit::Password);
    m_txtPassword->setMinimumHeight(40);

    m_btnTogglePass = new QPushButton("Afficher", card);
    m_btnTogglePass->setMinimumHeight(40);
    m_btnTogglePass->setCursor(Qt::PointingHandCursor);
    passRow->addWidget(m_txtPassword, 1);
    passRow->addWidget(m_btnTogglePass);
    layout->addLayout(passRow);

    layout->addSpacing(6);

    // Login button
    m_btnLogin = new QPushButton("Se connecter", card);
    m_btnLogin->setObjectName("primaryBtn");
    m_btnLogin->setMinimumHeight(44);
    m_btnLogin->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_btnLogin);

    outer->addWidget(card);
    outer->addStretch();

    connect(m_btnLogin, &QPushButton::clicked, this, &LoginWindow::handleLogin);
    connect(m_txtPassword, &QLineEdit::returnPressed, this, &LoginWindow::handleLogin);
    connect(m_txtUsername, &QLineEdit::returnPressed, this, [this]() { m_txtPassword->setFocus(); });
    connect(m_btnTogglePass, &QPushButton::clicked, this, &LoginWindow::togglePassword);

    m_txtUsername->setFocus();
}

void LoginWindow::showError(const QString& text)
{
    m_lblError->setText(text);
    m_lblError->setVisible(true);
}

void LoginWindow::togglePassword()
{
    const bool hidden = m_txtPassword->echoMode() == QLineEdit::Password;
    m_txtPassword->setEchoMode(hidden ? QLineEdit::Normal : QLineEdit::Password);
    m_btnTogglePass->setText(hidden ? "Masquer" : "Afficher");
}

void LoginWindow::handleLogin()
{
    const QString username = m_txtUsername->text().trimmed();
    const QString password = m_txtPassword->text();
    if (username.isEmpty() || password.isEmpty()) {
        showError("Veuillez saisir votre identifiant et votre mot de passe.");
        return;
    }

    m_btnLogin->setEnabled(false);
    m_btnLogin->setText("Connexion...");
    m_lblError->setVisible(false);

    QJsonObject body;
    body["username"] = username;
    body["password"] = password;

    m_api->post("auth/login", body, [this](bool ok, const QJsonValue& data, const QString& message) {
        m_btnLogin->setEnabled(true);
        m_btnLogin->setText("Se connecter");

        if (!ok) {
            showError(message);
            return;
        }

        const QJsonObject obj = data.toObject();
        const QString token = obj.value("token").toString();
        const QJsonObject userObj = obj.value("user").toObject();
        if (token.isEmpty() || userObj.isEmpty()) {
            showError("Réponse d'authentification invalide.");
            return;
        }

        m_api->setToken(token);
        m_user = User::fromJson(userObj);
        accept();
    });
}
