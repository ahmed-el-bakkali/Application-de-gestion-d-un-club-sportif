#include <QApplication>
#include <QIcon>
#include <QStyleFactory>

#include "declarations/ApiClient.h"
#include "declarations/LoginWindow.h"
#include "declarations/Theme.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Club Sportif");
    app.setWindowIcon(QIcon(":/assets/logo_rooster.png"));
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setStyleSheet(Theme::darkStyleSheet());

    ApiClient api;
    api.setBaseUrl(qEnvironmentVariable("CLUB_API_URL", "http://localhost/club_api/index.php"));

    while (true) {
        LoginWindow login(&api);
        if (login.exec() != QDialog::Accepted) {
            break;
        }

        auto user = login.takeUser();
        if (!user) {
            break;
        }

        bool wantLogout = false;
        MainWindow window(&api, std::move(user));
        QObject::connect(&window, &MainWindow::logoutRequested, &app, [&wantLogout, &window]() {
            wantLogout = true;
            window.close();
        });
        window.show();
        app.exec();

        if (!wantLogout) {
            break;
        }
    }

    return 0;
}
