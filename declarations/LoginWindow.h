#pragma once

#include <QDialog>
#include <memory>

#include "declarations/ApiClient.h"
#include "declarations/User.h"

class QLabel;
class QLineEdit;
class QPushButton;

class LoginWindow : public QDialog {
    Q_OBJECT
public:
    explicit LoginWindow(ApiClient* api, QWidget* parent = nullptr);

    std::unique_ptr<User> takeUser() { return std::move(m_user); }

private slots:
    void handleLogin();
    void togglePassword();

private:
    void showError(const QString& text);

    ApiClient* m_api;
    std::unique_ptr<User> m_user;

    QLineEdit* m_txtUsername = nullptr;
    QLineEdit* m_txtPassword = nullptr;
    QPushButton* m_btnTogglePass = nullptr;
    QPushButton* m_btnLogin = nullptr;
    QLabel* m_lblError = nullptr;
};
