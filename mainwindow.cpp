#include "mainwindow.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTime>
#include <QTimeEdit>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <algorithm>

namespace {

int jInt(const QJsonValue& v) {
    return v.isString() ? v.toString().toInt() : v.toInt();
}

double jDouble(const QJsonValue& v) {
    return v.isString() ? v.toString().toDouble() : v.toDouble();
}

QString formatDateFR(const QString& iso) {
    if (iso.isEmpty()) return "-";
    const QDate d = QDate::fromString(iso.left(10), "yyyy-MM-dd");
    return d.isValid() ? d.toString("dd/MM/yyyy") : iso;
}

QString formatTimeShort(const QString& t) {
    return t.size() >= 5 ? t.left(5) : t;
}

QString formatStatusFR(const QString& status) {
    if (status == "active") return "Actif";
    if (status == "expired") return "Expiré";
    if (status == "frozen") return "Gelé";
    if (status == "cancelled") return "Annulé";
    if (status == "on_leave") return "En congé";
    if (status == "terminated") return "Inactif";
    if (status == "scheduled") return "Planifiée";
    if (status == "completed") return "Terminée";
    if (status == "confirmed") return "Confirmée";
    if (status == "attended") return "Présent";
    if (status == "no_show") return "Absent";
    if (status == "cash") return "Espèces";
    if (status == "card") return "Carte";
    if (status == "transfer") return "Virement";
    if (status == "collective") return "Collective";
    if (status == "individuelle") return "Individuelle";
    return status;
}

QColor statusColor(const QString& status) {
    if (status == "active" || status == "confirmed" || status == "attended" || status == "scheduled")
        return QColor("#34d399");
    if (status == "frozen" || status == "on_leave")
        return QColor("#fbbf24");
    if (status == "expired" || status == "cancelled" || status == "no_show" || status == "terminated")
        return QColor("#f87171");
    return QColor("#94a3b8");
}

QTableWidgetItem* makeItem(const QString& text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter,
                           const QVariant& userData = {}) {
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(align);
    if (userData.isValid()) {
        item->setData(Qt::UserRole, userData);
    }
    return item;
}

QTableWidgetItem* makeStatusItem(const QString& status) {
    auto* item = makeItem(formatStatusFR(status), Qt::AlignCenter);
    item->setForeground(statusColor(status));
    QFont f = item->font();
    f.setBold(true);
    item->setFont(f);
    return item;
}

QString money(double amount) {
    return QString("%1 MAD").arg(QString::number(amount, 'f', 2));
}

QPixmap roundedSidebarLogo(const QString& path, int size, int radius) {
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

MainWindow::MainWindow(ApiClient* api, std::unique_ptr<User> user, QWidget* parent)
    : QMainWindow(parent)
    , m_api(api)
    , m_user(std::move(user))
{
    setWindowTitle(QString("Club Sportif - %1 (%2)").arg(m_user->fullName(), m_user->roleLabel()));
    setMinimumSize(1120, 700);
    resize(1260, 760);

    buildUi();

    if (isStaff()) {
        preloadCoachesAndPlans();
    }
    switchPage("dashboard");
}

// ============================================================
// Shell & Navigation
// ============================================================

void MainWindow::buildUi()
{
    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Sidebar
    auto* sidebar = new QFrame(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(250);
    auto* sbLayout = new QVBoxLayout(sidebar);
    sbLayout->setContentsMargins(16, 20, 16, 16);
    sbLayout->setSpacing(8);

    auto* brandRow = new QHBoxLayout();
    brandRow->setSpacing(10);
    auto* brandLogo = new QLabel(sidebar);
    brandLogo->setFixedSize(44, 44);
    const QPixmap logoPm = roundedSidebarLogo(":/assets/logo_rooster.png", 44, 10);
    if (!logoPm.isNull()) {
        brandLogo->setPixmap(logoPm);
    }
    brandLogo->setStyleSheet("border: 1px solid #2563eb; border-radius: 10px; background-color: #0b1220;");
    brandRow->addWidget(brandLogo);

    auto* brandText = new QVBoxLayout();
    brandText->setSpacing(1);
    auto* brandTitle = new QLabel("CLUB SPORTIF", sidebar);
    brandTitle->setObjectName("brandTitle");
    brandTitle->setStyleSheet("font-size: 16px; font-weight: 800; color: #f8fafc;");
    auto* brandSub = new QLabel("Gestion du club", sidebar);
    brandSub->setObjectName("brandSubtitle");
    brandText->addWidget(brandTitle);
    brandText->addWidget(brandSub);
    brandRow->addLayout(brandText, 1);
    sbLayout->addLayout(brandRow);
    sbLayout->addSpacing(10);

    // User card
    auto* userCard = new QFrame(sidebar);
    userCard->setObjectName("userCard");
    auto* ucLayout = new QHBoxLayout(userCard);
    ucLayout->setContentsMargins(10, 10, 10, 10);
    ucLayout->setSpacing(10);

    auto* avatar = new QLabel(m_user->firstName().left(1).toUpper(), userCard);
    avatar->setObjectName("avatarCircle");
    avatar->setFixedSize(36, 36);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setStyleSheet(QString("background-color: %1; color: #0f172a; border-radius: 18px; font-weight: 800;")
                              .arg(m_user->badgeColor()));
    ucLayout->addWidget(avatar);

    auto* uInfo = new QVBoxLayout();
    uInfo->setSpacing(3);
    auto* uName = new QLabel(m_user->fullName(), userCard);
    uName->setObjectName("userNameLabel");
    auto* roleBadge = new QLabel(m_user->roleLabel(), userCard);
    roleBadge->setObjectName("roleBadge");
    roleBadge->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    roleBadge->setStyleSheet(
        QString("background-color: %1; color: #0b1220; border-radius: 6px; padding: 2px 7px; font-size: 10px; font-weight: 800;")
            .arg(m_user->badgeColor())
    );
    uInfo->addWidget(uName);
    uInfo->addWidget(roleBadge);
    ucLayout->addLayout(uInfo, 1);
    sbLayout->addWidget(userCard);

    sbLayout->addSpacing(10);

    // Stacked pages
    m_stack = new QStackedWidget(central);

    auto* navContainer = new QVBoxLayout();
    navContainer->setSpacing(4);
    sbLayout->addLayout(navContainer);

    auto registerNav = [&](const QString& key, const QString& label, QWidget* page) {
        const int idx = m_stack->addWidget(page);
        m_pageIndex[key] = idx;

        auto* btn = new QPushButton(label, sidebar);
        btn->setProperty("class", "navBtn");
        btn->setCursor(Qt::PointingHandCursor);
        btn->setMinimumHeight(38);
        m_navButtons[key] = btn;
        navContainer->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, key]() { switchPage(key); });
    };

    if (isStaff()) {
        registerNav("dashboard", "Tableau de bord", createStaffDashboardPage());
        if (isAdmin()) {
            registerNav("employees", "Employés", createEmployeesPage());
        }
        registerNav("members", "Adhérents", createMembersPage());
        registerNav("memberships", "Abonnements & Formules", createMembershipsPage());
        registerNav("sessions", "Séances", createSessionsPage());
        registerNav("reservations", "Réservations", createReservationsPage());
        registerNav("payments", "Paiements", createPaymentsPage());
        registerNav("profile", "Mon Profil", createProfilePage());
    } else {
        registerNav("dashboard", "Tableau de bord", createMemberDashboardPage());
        registerNav("my_membership", "Mon Abonnement", createMyMembershipPage());
        registerNav("classes", "Cours disponibles", createAvailableClassesPage());
        registerNav("my_reservations", "Mes Réservations", createMyReservationsPage());
        registerNav("profile", "Mon Profil", createProfilePage());
    }

    sbLayout->addStretch();

    auto* btnLogout = new QPushButton("Déconnexion", sidebar);
    btnLogout->setObjectName("btnLogout");
    btnLogout->setCursor(Qt::PointingHandCursor);
    connect(btnLogout, &QPushButton::clicked, this, &MainWindow::handleLogout);
    sbLayout->addWidget(btnLogout);

    root->addWidget(sidebar);
    root->addWidget(m_stack, 1);

    statusBar()->showMessage(QString("Connecté en tant que %1 (%2)")
                                 .arg(m_user->fullName(), m_user->roleLabel()));
}

void MainWindow::switchPage(const QString& key)
{
    if (!m_pageIndex.contains(key)) return;
    m_currentPage = key;
    m_stack->setCurrentIndex(m_pageIndex[key]);

    for (auto it = m_navButtons.begin(); it != m_navButtons.end(); ++it) {
        it.value()->setProperty("active", it.key() == key);
        it.value()->style()->unpolish(it.value());
        it.value()->style()->polish(it.value());
    }
    refreshCurrentPage();
}

void MainWindow::refreshCurrentPage()
{
    if (m_currentPage == "dashboard") loadDashboard();
    else if (m_currentPage == "employees") loadEmployees();
    else if (m_currentPage == "members") loadMembers();
    else if (m_currentPage == "memberships") { loadMemberships(); loadPlans(); }
    else if (m_currentPage == "sessions") loadSessions();
    else if (m_currentPage == "reservations") loadReservations();
    else if (m_currentPage == "payments") loadPayments();
    else if (m_currentPage == "my_membership") loadMyMembership();
    else if (m_currentPage == "classes") loadAvailableClasses();
    else if (m_currentPage == "my_reservations") loadMyReservations();
}

void MainWindow::handleLogout()
{
    m_api->post("auth/logout", QJsonObject{}, [this](bool, const QJsonValue&, const QString&) {
        m_api->clearToken();
        emit logoutRequested();
    });
}

// ============================================================
// UI Helpers
// ============================================================

QWidget* MainWindow::makePageHeader(const QString& title, const QString& subtitle, QPushButton* extraBtn)
{
    auto* wrap = new QWidget();
    auto* row = new QHBoxLayout(wrap);
    row->setContentsMargins(0, 0, 0, 6);

    auto* left = new QVBoxLayout();
    left->setSpacing(2);
    auto* lblT = new QLabel(title, wrap);
    lblT->setObjectName("pageTitle");
    auto* lblS = new QLabel(subtitle, wrap);
    lblS->setObjectName("pageSubtitle");
    left->addWidget(lblT);
    left->addWidget(lblS);
    row->addLayout(left, 1);

    auto* btnRefresh = new QPushButton("Actualiser", wrap);
    btnRefresh->setCursor(Qt::PointingHandCursor);
    connect(btnRefresh, &QPushButton::clicked, this, &MainWindow::refreshCurrentPage);
    row->addWidget(btnRefresh);

    if (extraBtn) {
        extraBtn->setCursor(Qt::PointingHandCursor);
        row->addWidget(extraBtn);
    }
    return wrap;
}

QWidget* MainWindow::makeStatCard(const QString& title, const QString& value,
                                  const QString& accentColor, QLabel** outValueLabel)
{
    auto* card = new QFrame();
    card->setProperty("class", "statCard");
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(16, 14, 16, 14);
    lay->setSpacing(6);

    auto* bar = new QFrame(card);
    bar->setFixedHeight(3);
    bar->setFixedWidth(36);
    bar->setStyleSheet(QString("background-color: %1; border-radius: 2px;").arg(accentColor));
    lay->addWidget(bar);

    auto* lblT = new QLabel(title, card);
    lblT->setProperty("class", "statTitle");
    auto* lblV = new QLabel(value, card);
    lblV->setProperty("class", "statValue");
    lay->addWidget(lblT);
    lay->addWidget(lblV);

    if (outValueLabel) *outValueLabel = lblV;
    return card;
}

QTableWidget* MainWindow::makeTable(const QStringList& headers)
{
    auto* t = new QTableWidget();
    t->setColumnCount(headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(38);
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    return t;
}

void MainWindow::showStatus(const QString& msg, bool isError)
{
    statusBar()->setStyleSheet(isError ? "color: #f87171;" : "color: #6ee7b7;");
    statusBar()->showMessage(msg, 5000);
}

int MainWindow::selectedRowId(QTableWidget* table) const
{
    if (!table) return -1;
    const int row = table->currentRow();
    if (row < 0 || !table->item(row, 0)) return -1;
    return table->item(row, 0)->data(Qt::UserRole).toInt();
}

void MainWindow::preloadCoachesAndPlans()
{
    if (isAdmin()) {
        m_api->get("employees", [this](bool ok, const QJsonValue& data, const QString&) {
            if (ok) m_cachedEmployees = data.toArray();
        });
    }
    m_api->get("plans", [this](bool ok, const QJsonValue& data, const QString&) {
        if (ok) m_cachedPlans = data.toArray();
    });
    m_api->get("members", [this](bool ok, const QJsonValue& data, const QString&) {
        if (ok) m_cachedMembers = data.toArray();
    });
    m_api->get("sessions", [this](bool ok, const QJsonValue& data, const QString&) {
        if (ok) m_cachedSessions = data.toArray();
    });
}

// ============================================================
// Page Builders
// ============================================================

QWidget* MainWindow::createStaffDashboardPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(16);

    const QString subtitle = isAdmin()
        ? "Vue d'ensemble complète du club, des équipes et des revenus"
        : "Suivi quotidien des adhérents, des abonnements et des séances du jour";
    lay->addWidget(makePageHeader("Tableau de bord", subtitle));

    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);
    if (isAdmin()) {
        kpiRow->addWidget(makeStatCard("Adhérents", "-", "#3b82f6", &m_dashCard1Val));
        kpiRow->addWidget(makeStatCard("Abonnements actifs", "-", "#10b981", &m_dashCard2Val));
        kpiRow->addWidget(makeStatCard("Employés actifs", "-", "#f59e0b", &m_dashCard3Val));
        kpiRow->addWidget(makeStatCard("Séances à venir", "-", "#8b5cf6", &m_dashCard4Val));
        kpiRow->addWidget(makeStatCard("Revenus totaux", "-", "#06b6d4", &m_dashCard5Val));
    } else {
        kpiRow->addWidget(makeStatCard("Adhérents inscrits", "-", "#3b82f6", &m_dashCard1Val));
        kpiRow->addWidget(makeStatCard("Abonnements actifs", "-", "#10b981", &m_dashCard2Val));
        kpiRow->addWidget(makeStatCard("Expirent sous 7 j", "-", "#f59e0b", &m_dashCard3Val));
        kpiRow->addWidget(makeStatCard("Séances aujourd'hui", "-", "#8b5cf6", &m_dashCard4Val));
        kpiRow->addWidget(makeStatCard("Réservations confirmées", "-", "#06b6d4", &m_dashCard5Val));
    }
    lay->addLayout(kpiRow);

    auto* tablesRow = new QHBoxLayout();
    tablesRow->setSpacing(14);

    // Left panel
    auto* leftCard = new QFrame();
    leftCard->setObjectName("card");
    auto* leftLay = new QVBoxLayout(leftCard);
    leftLay->setContentsMargins(14, 14, 14, 14);
    m_dashLeftTitle = new QLabel("Prochaines séances", leftCard);
    m_dashLeftTitle->setProperty("class", "sectionTitle");
    leftLay->addWidget(m_dashLeftTitle);
    m_dashLeftTable = makeTable({"Sport", "Date", "Heure", "Places"});
    m_dashLeftTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    leftLay->addWidget(m_dashLeftTable, 1);

    // Right panel
    auto* rightCard = new QFrame();
    rightCard->setObjectName("card");
    auto* rightLay = new QVBoxLayout(rightCard);
    rightLay->setContentsMargins(14, 14, 14, 14);
    m_dashRightTitle = new QLabel(isAdmin() ? "Derniers paiements" : "Abonnements expirant bientôt", rightCard);
    m_dashRightTitle->setProperty("class", "sectionTitle");
    rightLay->addWidget(m_dashRightTitle);
    m_dashRightTable = makeTable(isAdmin()
                                     ? QStringList{"Adhérent", "Montant", "Méthode", "Date"}
                                     : QStringList{"Adhérent", "Formule", "Expiration", "Jours"});
    m_dashRightTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    rightLay->addWidget(m_dashRightTable, 1);

    tablesRow->addWidget(leftCard, 1);
    tablesRow->addWidget(rightCard, 1);
    lay->addLayout(tablesRow, 1);
    return page;
}

QWidget* MainWindow::createMemberDashboardPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(16);

    auto* btnBrowse = new QPushButton("Réserver un cours", page);
    btnBrowse->setObjectName("primaryBtn");
    connect(btnBrowse, &QPushButton::clicked, this, [this]() { switchPage("classes"); });
    lay->addWidget(makePageHeader(QString("Bienvenue, %1").arg(m_user->firstName()),
                                  "Consultez votre abonnement et vos prochains cours", btnBrowse));

    // Hero card for active membership
    auto* hero = new QFrame(page);
    hero->setObjectName("heroCard");
    auto* hLay = new QVBoxLayout(hero);
    hLay->setContentsMargins(22, 20, 22, 20);
    hLay->setSpacing(10);

    auto* topRow = new QHBoxLayout();
    auto* lblTag = new QLabel("MON ABONNEMENT ACTUEL", hero);
    lblTag->setStyleSheet("font-size: 11px; font-weight: 700; color: #93c5fd; letter-spacing: 0.6px;");
    m_memHeroStatus = new QLabel("-", hero);
    m_memHeroStatus->setStyleSheet("background-color: #1e293b; color: #e2e8f0; border-radius: 10px; padding: 3px 10px; font-size: 11px; font-weight: 700;");
    topRow->addWidget(lblTag);
    topRow->addStretch();
    topRow->addWidget(m_memHeroStatus);
    hLay->addLayout(topRow);

    m_memHeroPlan = new QLabel("Chargement...", hero);
    m_memHeroPlan->setStyleSheet("font-size: 26px; font-weight: 800; color: #f8fafc;");
    hLay->addWidget(m_memHeroPlan);

    m_memHeroDates = new QLabel("-", hero);
    m_memHeroDates->setStyleSheet("font-size: 13px; color: #cbd5e1;");
    hLay->addWidget(m_memHeroDates);

    m_memHeroProgress = new QProgressBar(hero);
    m_memHeroProgress->setRange(0, 100);
    m_memHeroProgress->setValue(0);
    hLay->addWidget(m_memHeroProgress);

    m_memHeroDays = new QLabel("-", hero);
    m_memHeroDays->setStyleSheet("font-size: 12px; color: #94a3b8; font-weight: 600;");
    hLay->addWidget(m_memHeroDays);
    lay->addWidget(hero);

    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);
    kpiRow->addWidget(makeStatCard("Cours à venir", "-", "#3b82f6", &m_memUpcomingVal));
    kpiRow->addWidget(makeStatCard("Séances suivies", "-", "#10b981", &m_memAttendedVal));
    lay->addLayout(kpiRow);

    auto* card = new QFrame(page);
    card->setObjectName("card");
    auto* cLay = new QVBoxLayout(card);
    cLay->setContentsMargins(14, 14, 14, 14);
    auto* sec = new QLabel("Mes prochaines séances réservées", card);
    sec->setProperty("class", "sectionTitle");
    cLay->addWidget(sec);
    m_memDashTable = makeTable({"Sport", "Date", "Heure", "Salle", "Coach", "Type"});
    m_memDashTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    cLay->addWidget(m_memDashTable, 1);
    lay->addWidget(card, 1);
    return page;
}

QWidget* MainWindow::createEmployeesPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    auto* btnAdd = new QPushButton("+ Ajouter un employé", page);
    btnAdd->setObjectName("primaryBtn");
    connect(btnAdd, &QPushButton::clicked, this, [this]() { openEmployeeDialog(); });
    lay->addWidget(makePageHeader("Gestion des employés",
                                  "Ajoutez, modifiez ou désactivez les membres de votre équipe", btnAdd));

    auto* toolbar = new QHBoxLayout();
    m_empSearch = new QLineEdit(page);
    m_empSearch->setPlaceholderText("Rechercher par nom, poste ou identifiant...");
    m_empSearch->setClearButtonEnabled(true);
    m_empSearch->setMaximumWidth(340);
    connect(m_empSearch, &QLineEdit::textChanged, this, &MainWindow::loadEmployees);

    auto* btnEdit = new QPushButton("Modifier", page);
    auto* btnReset = new QPushButton("Réinit. mot de passe", page);
    auto* btnDel = new QPushButton("Supprimer", page);
    btnDel->setObjectName("dangerBtn");

    connect(btnEdit, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_empTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez un employé."); return; }
        for (const auto& v : m_cachedEmployees) {
            if (jInt(v.toObject().value("id")) == id) { openEmployeeDialog(v.toObject()); return; }
        }
    });
    connect(btnReset, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_empTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez un employé."); return; }
        resetUserPasswordDialog("employee", id, m_empTable->item(m_empTable->currentRow(), 2)->text());
    });
    connect(btnDel, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_empTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez un employé."); return; }
        if (QMessageBox::question(this, "Supprimer", "Supprimer définitivement cet employé ?") != QMessageBox::Yes) return;
        QUrlQuery q; q.addQueryItem("id", QString::number(id));
        m_api->del("employees", q, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Employé supprimé." : msg, !ok);
            if (ok) loadEmployees();
        });
    });

    toolbar->addWidget(m_empSearch);
    toolbar->addStretch();
    toolbar->addWidget(btnEdit);
    toolbar->addWidget(btnReset);
    toolbar->addWidget(btnDel);
    lay->addLayout(toolbar);

    m_empTable = makeTable({"ID", "Identifiant", "Nom complet", "Poste", "Email", "Téléphone", "Embauche", "Salaire", "Statut"});
    m_empTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_empTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    lay->addWidget(m_empTable, 1);
    return page;
}

QWidget* MainWindow::createMembersPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    auto* btnAdd = new QPushButton("+ Ajouter un adhérent", page);
    btnAdd->setObjectName("primaryBtn");
    connect(btnAdd, &QPushButton::clicked, this, [this]() { openMemberDialog(); });
    lay->addWidget(makePageHeader("Gestion des adhérents",
                                  "Gérez les membres, leurs abonnements et consultez leur historique", btnAdd));

    auto* toolbar = new QHBoxLayout();
    m_memSearch = new QLineEdit(page);
    m_memSearch->setPlaceholderText("Rechercher par nom, identifiant ou téléphone...");
    m_memSearch->setClearButtonEnabled(true);
    m_memSearch->setMaximumWidth(340);
    connect(m_memSearch, &QLineEdit::textChanged, this, &MainWindow::loadMembers);

    auto* btnAssign = new QPushButton("Abonner / Renouveler", page);
    btnAssign->setObjectName("successBtn");
    auto* btnHistory = new QPushButton("Historique", page);
    auto* btnEdit = new QPushButton("Modifier", page);
    auto* btnReset = new QPushButton("Mot de passe", page);
    auto* btnDel = new QPushButton("Supprimer", page);
    btnDel->setObjectName("dangerBtn");

    connect(btnAssign, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_memTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez un adhérent."); return; }
        openAssignMembershipDialog(id);
    });
    connect(btnHistory, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_memTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez un adhérent."); return; }
        openMemberHistoryDialog(id, m_memTable->item(m_memTable->currentRow(), 2)->text());
    });
    connect(btnEdit, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_memTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez un adhérent."); return; }
        for (const auto& v : m_cachedMembers) {
            if (jInt(v.toObject().value("id")) == id) { openMemberDialog(v.toObject()); return; }
        }
    });
    connect(btnReset, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_memTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez un adhérent."); return; }
        resetUserPasswordDialog("member", id, m_memTable->item(m_memTable->currentRow(), 2)->text());
    });
    connect(btnDel, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_memTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez un adhérent."); return; }
        if (QMessageBox::question(this, "Supprimer", "Supprimer cet adhérent et tout son historique ?") != QMessageBox::Yes) return;
        QUrlQuery q; q.addQueryItem("id", QString::number(id));
        m_api->del("members", q, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Adhérent supprimé." : msg, !ok);
            if (ok) loadMembers();
        });
    });

    toolbar->addWidget(m_memSearch);
    toolbar->addStretch();
    toolbar->addWidget(btnAssign);
    toolbar->addWidget(btnHistory);
    toolbar->addWidget(btnEdit);
    toolbar->addWidget(btnReset);
    toolbar->addWidget(btnDel);
    lay->addLayout(toolbar);

    m_memTable = makeTable({"ID", "Identifiant", "Nom complet", "Âge", "Téléphone", "Inscription", "Formule", "Fin", "Statut"});
    m_memTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    lay->addWidget(m_memTable, 1);
    return page;
}

QWidget* MainWindow::createMembershipsPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    auto* btnAssign = new QPushButton("+ Nouvel abonnement", page);
    btnAssign->setObjectName("primaryBtn");
    connect(btnAssign, &QPushButton::clicked, this, [this]() { openAssignMembershipDialog(); });
    lay->addWidget(makePageHeader("Abonnements & Formules",
                                  "Suivez les dates de début/fin, renouvellements et tarifs", btnAssign));

    auto* tabs = new QTabWidget(page);

    // Tab 1: Memberships
    auto* msTab = new QWidget();
    auto* msLay = new QVBoxLayout(msTab);
    msLay->setContentsMargins(12, 12, 12, 12);

    auto* msBar = new QHBoxLayout();
    m_msStatusFilter = new QComboBox(msTab);
    m_msStatusFilter->addItem("Tous les statuts", "all");
    m_msStatusFilter->addItem("Actifs", "active");
    m_msStatusFilter->addItem("Expirent sous 7 j", "expiring");
    m_msStatusFilter->addItem("Expirés", "expired");
    m_msStatusFilter->addItem("Gelés", "frozen");
    m_msStatusFilter->addItem("Annulés", "cancelled");
    connect(m_msStatusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::loadMemberships);

    auto* btnFreeze = new QPushButton("Geler", msTab);
    auto* btnActivate = new QPushButton("Réactiver", msTab);
    auto* btnCancel = new QPushButton("Annuler", msTab);
    btnCancel->setObjectName("dangerBtn");

    connect(btnFreeze, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_msTable);
        if (id > 0) updateMembershipStatus(id, "frozen");
    });
    connect(btnActivate, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_msTable);
        if (id > 0) updateMembershipStatus(id, "active");
    });
    connect(btnCancel, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_msTable);
        if (id > 0) updateMembershipStatus(id, "cancelled");
    });

    msBar->addWidget(new QLabel("Filtre :", msTab));
    msBar->addWidget(m_msStatusFilter);
    msBar->addStretch();
    msBar->addWidget(btnFreeze);
    msBar->addWidget(btnActivate);
    msBar->addWidget(btnCancel);
    msLay->addLayout(msBar);

    m_msTable = makeTable({"ID", "Adhérent", "Formule", "Début", "Fin", "Jours restants", "Prix payé", "Statut"});
    m_msTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    msLay->addWidget(m_msTable, 1);
    tabs->addTab(msTab, "Abonnements des membres");

    // Tab 2: Plans
    auto* planTab = new QWidget();
    auto* pLay = new QVBoxLayout(planTab);
    pLay->setContentsMargins(12, 12, 12, 12);

    if (isAdmin()) {
        auto* pBar = new QHBoxLayout();
        auto* btnAddP = new QPushButton("+ Ajouter une formule", planTab);
        btnAddP->setObjectName("primaryBtn");
        auto* btnEditP = new QPushButton("Modifier", planTab);
        auto* btnDelP = new QPushButton("Supprimer", planTab);
        btnDelP->setObjectName("dangerBtn");

        connect(btnAddP, &QPushButton::clicked, this, [this]() { openPlanDialog(); });
        connect(btnEditP, &QPushButton::clicked, this, [this]() {
            const int id = selectedRowId(m_planTable);
            if (id <= 0) return;
            for (const auto& v : m_cachedPlans) {
                if (jInt(v.toObject().value("id")) == id) { openPlanDialog(v.toObject()); return; }
            }
        });
        connect(btnDelP, &QPushButton::clicked, this, [this]() {
            const int id = selectedRowId(m_planTable);
            if (id <= 0) return;
            if (QMessageBox::question(this, "Supprimer", "Supprimer cette formule ?") != QMessageBox::Yes) return;
            QUrlQuery q; q.addQueryItem("id", QString::number(id));
            m_api->del("plans", q, [this](bool ok, const QJsonValue&, const QString& msg) {
                showStatus(ok ? "Formule supprimée." : msg, !ok);
                if (ok) loadPlans();
            });
        });

        pBar->addStretch();
        pBar->addWidget(btnAddP);
        pBar->addWidget(btnEditP);
        pBar->addWidget(btnDelP);
        pLay->addLayout(pBar);
    }

    m_planTable = makeTable({"ID", "Formule", "Durée (jours)", "Prix", "Description", "Active"});
    m_planTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    pLay->addWidget(m_planTable, 1);
    tabs->addTab(planTab, "Formules & Tarifs");

    lay->addWidget(tabs, 1);
    return page;
}

QWidget* MainWindow::createSessionsPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    auto* btnAdd = new QPushButton("+ Nouvelle séance", page);
    btnAdd->setObjectName("primaryBtn");
    connect(btnAdd, &QPushButton::clicked, this, [this]() { openSessionDialog(); });
    lay->addWidget(makePageHeader("Gestion des séances",
                                  "Planifiez les cours collectifs et individuels et gérez les présences", btnAdd));

    auto* bar = new QHBoxLayout();
    m_sessSearch = new QLineEdit(page);
    m_sessSearch->setPlaceholderText("Rechercher sport, salle ou coach...");
    m_sessSearch->setClearButtonEnabled(true);
    m_sessSearch->setMaximumWidth(280);
    connect(m_sessSearch, &QLineEdit::textChanged, this, &MainWindow::loadSessions);

    m_sessTypeFilter = new QComboBox(page);
    m_sessTypeFilter->addItem("Tous types", "all");
    m_sessTypeFilter->addItem("Collective", "collective");
    m_sessTypeFilter->addItem("Individuelle", "individuelle");
    connect(m_sessTypeFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::loadSessions);

    auto* btnRoster = new QPushButton("Inscrits / Présences", page);
    btnRoster->setObjectName("successBtn");
    auto* btnEdit = new QPushButton("Modifier", page);
    auto* btnDel = new QPushButton("Supprimer", page);
    btnDel->setObjectName("dangerBtn");

    connect(btnRoster, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_sessTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez une séance."); return; }
        const int r = m_sessTable->currentRow();
        openSessionRosterDialog(id, QString("%1 - %2 à %3").arg(
            m_sessTable->item(r, 1)->text(),
            m_sessTable->item(r, 2)->text(),
            m_sessTable->item(r, 3)->text()));
    });
    connect(btnEdit, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_sessTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez une séance."); return; }
        for (const auto& v : m_cachedSessions) {
            if (jInt(v.toObject().value("id")) == id) { openSessionDialog(v.toObject()); return; }
        }
    });
    connect(btnDel, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_sessTable);
        if (id <= 0) return;
        if (QMessageBox::question(this, "Supprimer", "Supprimer cette séance et ses réservations ?") != QMessageBox::Yes) return;
        QUrlQuery q; q.addQueryItem("id", QString::number(id));
        m_api->del("sessions", q, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Séance supprimée." : msg, !ok);
            if (ok) loadSessions();
        });
    });

    bar->addWidget(m_sessSearch);
    bar->addWidget(m_sessTypeFilter);
    bar->addStretch();
    bar->addWidget(btnRoster);
    bar->addWidget(btnEdit);
    bar->addWidget(btnDel);
    lay->addLayout(bar);

    m_sessTable = makeTable({"ID", "Sport", "Date", "Heure", "Durée", "Salle", "Coach", "Type", "Places", "Statut"});
    m_sessTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    lay->addWidget(m_sessTable, 1);
    return page;
}

QWidget* MainWindow::createReservationsPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    auto* btnNew = new QPushButton("+ Nouvelle réservation", page);
    btnNew->setObjectName("primaryBtn");
    connect(btnNew, &QPushButton::clicked, this, &MainWindow::openNewReservationDialog);
    lay->addWidget(makePageHeader("Gestion des réservations",
                                  "Inscrivez les adhérents et suivez la présence aux cours", btnNew));

    auto* bar = new QHBoxLayout();
    m_resStatusFilter = new QComboBox(page);
    m_resStatusFilter->addItem("Tous les statuts", "all");
    m_resStatusFilter->addItem("Confirmées", "confirmed");
    m_resStatusFilter->addItem("Présents", "attended");
    m_resStatusFilter->addItem("Absents", "no_show");
    m_resStatusFilter->addItem("Annulées", "cancelled");
    connect(m_resStatusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::loadReservations);

    auto* btnAtt = new QPushButton("Marquer présent", page);
    btnAtt->setObjectName("successBtn");
    auto* btnNoShow = new QPushButton("Marquer absent", page);
    auto* btnCancel = new QPushButton("Annuler", page);
    auto* btnDel = new QPushButton("Supprimer", page);
    btnDel->setObjectName("dangerBtn");

    connect(btnAtt, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_resTable);
        if (id > 0) updateReservationStatus(id, "attended");
    });
    connect(btnNoShow, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_resTable);
        if (id > 0) updateReservationStatus(id, "no_show");
    });
    connect(btnCancel, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_resTable);
        if (id > 0) updateReservationStatus(id, "cancelled");
    });
    connect(btnDel, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_resTable);
        if (id <= 0) return;
        if (QMessageBox::question(this, "Supprimer", "Supprimer cette réservation ?") != QMessageBox::Yes) return;
        QUrlQuery q; q.addQueryItem("id", QString::number(id));
        m_api->del("reservations", q, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Réservation supprimée." : msg, !ok);
            if (ok) loadReservations();
        });
    });

    bar->addWidget(new QLabel("Statut :", page));
    bar->addWidget(m_resStatusFilter);
    bar->addStretch();
    bar->addWidget(btnAtt);
    bar->addWidget(btnNoShow);
    bar->addWidget(btnCancel);
    bar->addWidget(btnDel);
    lay->addLayout(bar);

    m_resTable = makeTable({"ID", "Adhérent", "Sport", "Date", "Heure", "Salle", "Type", "Statut"});
    m_resTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_resTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    lay->addWidget(m_resTable, 1);
    return page;
}

QWidget* MainWindow::createPaymentsPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    lay->addWidget(makePageHeader("Paiements & Recettes",
                                  "Historique des paiements enregistrés pour les abonnements"));

    auto* bar = new QHBoxLayout();
    m_payMethodFilter = new QComboBox(page);
    m_payMethodFilter->addItem("Toutes méthodes", "all");
    m_payMethodFilter->addItem("Espèces", "cash");
    m_payMethodFilter->addItem("Carte", "card");
    m_payMethodFilter->addItem("Virement", "transfer");
    connect(m_payMethodFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::loadPayments);

    m_payTotalLabel = new QLabel("Total : 0.00 MAD", page);
    m_payTotalLabel->setStyleSheet(
        "background-color: rgba(16, 185, 129, 0.14); color: #6ee7b7;"
        "border: 1px solid rgba(16, 185, 129, 0.35); border-radius: 8px; padding: 6px 14px; font-weight: 700;"
    );

    bar->addWidget(new QLabel("Méthode :", page));
    bar->addWidget(m_payMethodFilter);
    bar->addStretch();
    bar->addWidget(m_payTotalLabel);
    lay->addLayout(bar);

    m_payTable = makeTable({"ID", "Adhérent", "Formule", "Montant", "Méthode", "Date", "Enregistré par"});
    m_payTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    lay->addWidget(m_payTable, 1);
    return page;
}

QWidget* MainWindow::createMyMembershipPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(14);

    lay->addWidget(makePageHeader("Mon Abonnement",
                                  "Dates de validité, historique des formules et paiements"));

    auto* hero = new QFrame(page);
    hero->setObjectName("heroCard");
    auto* hLay = new QVBoxLayout(hero);
    hLay->setContentsMargins(22, 18, 22, 18);
    hLay->setSpacing(8);

    auto* top = new QHBoxLayout();
    m_myMsPlan = new QLabel("Chargement...", hero);
    m_myMsPlan->setStyleSheet("font-size: 22px; font-weight: 800; color: #f8fafc;");
    m_myMsStatus = new QLabel("-", hero);
    m_myMsStatus->setStyleSheet("background-color: #1e293b; border-radius: 8px; padding: 3px 10px; font-weight: 700;");
    top->addWidget(m_myMsPlan);
    top->addStretch();
    top->addWidget(m_myMsStatus);
    hLay->addLayout(top);

    m_myMsRange = new QLabel("-", hero);
    m_myMsRange->setStyleSheet("color: #cbd5e1; font-size: 13px;");
    hLay->addWidget(m_myMsRange);

    m_myMsProgress = new QProgressBar(hero);
    m_myMsProgress->setRange(0, 100);
    hLay->addWidget(m_myMsProgress);

    m_myMsDays = new QLabel("-", hero);
    m_myMsDays->setStyleSheet("color: #94a3b8; font-weight: 600; font-size: 12px;");
    hLay->addWidget(m_myMsDays);
    lay->addWidget(hero);

    auto* tabs = new QTabWidget(page);
    m_myMsHistoryTable = makeTable({"ID", "Formule", "Début", "Fin", "Prix payé", "Statut"});
    m_myMsHistoryTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tabs->addTab(m_myMsHistoryTable, "Historique des abonnements");

    m_myPayHistoryTable = makeTable({"ID", "Formule", "Montant", "Méthode", "Date"});
    m_myPayHistoryTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tabs->addTab(m_myPayHistoryTable, "Historique des paiements");
    lay->addWidget(tabs, 1);
    return page;
}

QWidget* MainWindow::createAvailableClassesPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    lay->addWidget(makePageHeader("Cours disponibles",
                                  "Parcourez les séances à venir et inscrivez-vous en un clic"));

    auto* bar = new QHBoxLayout();
    m_clsSearch = new QLineEdit(page);
    m_clsSearch->setPlaceholderText("Rechercher un sport, coach ou salle...");
    m_clsSearch->setClearButtonEnabled(true);
    m_clsSearch->setMaximumWidth(300);
    connect(m_clsSearch, &QLineEdit::textChanged, this, &MainWindow::loadAvailableClasses);

    m_clsTypeFilter = new QComboBox(page);
    m_clsTypeFilter->addItem("Tous types", "all");
    m_clsTypeFilter->addItem("Collective", "collective");
    m_clsTypeFilter->addItem("Individuelle", "individuelle");
    connect(m_clsTypeFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::loadAvailableClasses);

    bar->addWidget(m_clsSearch);
    bar->addWidget(m_clsTypeFilter);
    bar->addStretch();
    lay->addLayout(bar);

    m_clsTable = makeTable({"ID", "Sport", "Date", "Heure", "Durée", "Salle", "Coach", "Type", "Places", "Action"});
    m_clsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_clsTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
    m_clsTable->setColumnWidth(9, 130);
    lay->addWidget(m_clsTable, 1);
    return page;
}

QWidget* MainWindow::createMyReservationsPage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    lay->addWidget(makePageHeader("Mes Réservations",
                                  "Vos cours à venir et l'historique de vos participations"));

    auto* bar = new QHBoxLayout();
    auto* btnCancel = new QPushButton("Annuler la réservation sélectionnée", page);
    btnCancel->setObjectName("dangerBtn");
    connect(btnCancel, &QPushButton::clicked, this, [this]() {
        const int id = selectedRowId(m_myResTable);
        if (id <= 0) { QMessageBox::information(this, "Sélection", "Sélectionnez une réservation confirmée."); return; }
        cancelReservationAsMember(id);
    });
    bar->addStretch();
    bar->addWidget(btnCancel);
    lay->addLayout(bar);

    m_myResTable = makeTable({"ID", "Sport", "Date", "Heure", "Salle", "Type", "Statut"});
    m_myResTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    lay->addWidget(m_myResTable, 1);
    return page;
}

QWidget* MainWindow::createProfilePage()
{
    auto* page = new QWidget();
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(16);

    lay->addWidget(makePageHeader("Mon Profil",
                                  "Mettez à jour vos coordonnées et votre mot de passe"));

    auto* row = new QHBoxLayout();
    row->setSpacing(16);

    // Info card
    auto* grpInfo = new QGroupBox("Informations personnelles", page);
    auto* fInfo = new QFormLayout(grpInfo);
    fInfo->setSpacing(12);
    fInfo->addRow("Identifiant :", new QLabel(m_user->username()));
    fInfo->addRow("Nom complet :", new QLabel(m_user->fullName()));
    fInfo->addRow("Rôle :", new QLabel(m_user->roleLabel()));

    m_profEmail = new QLineEdit(m_user->email(), grpInfo);
    m_profPhone = new QLineEdit(m_user->phone(), grpInfo);
    fInfo->addRow("Email :", m_profEmail);
    fInfo->addRow("Téléphone :", m_profPhone);

    if (auto* mem = dynamic_cast<Member*>(m_user.get())) {
        fInfo->addRow("Inscription :", new QLabel(formatDateFR(mem->registrationDate())));
        m_profEmergency = new QLineEdit(mem->emergencyContact(), grpInfo);
        fInfo->addRow("Contact d'urgence :", m_profEmergency);
    } else if (auto* emp = dynamic_cast<Employee*>(m_user.get())) {
        fInfo->addRow("Poste :", new QLabel(emp->position()));
        fInfo->addRow("Date d'embauche :", new QLabel(formatDateFR(emp->hireDate())));
    }

    auto* btnSaveProf = new QPushButton("Enregistrer les modifications", grpInfo);
    btnSaveProf->setObjectName("primaryBtn");
    btnSaveProf->setCursor(Qt::PointingHandCursor);
    connect(btnSaveProf, &QPushButton::clicked, this, &MainWindow::saveProfile);
    fInfo->addRow("", btnSaveProf);

    // Password card
    auto* grpPass = new QGroupBox("Changer le mot de passe", page);
    auto* fPass = new QFormLayout(grpPass);
    fPass->setSpacing(12);
    m_profOldPass = new QLineEdit(grpPass);
    m_profOldPass->setEchoMode(QLineEdit::Password);
    m_profNewPass = new QLineEdit(grpPass);
    m_profNewPass->setEchoMode(QLineEdit::Password);
    m_profConfirmPass = new QLineEdit(grpPass);
    m_profConfirmPass->setEchoMode(QLineEdit::Password);
    fPass->addRow("Mot de passe actuel :", m_profOldPass);
    fPass->addRow("Nouveau mot de passe :", m_profNewPass);
    fPass->addRow("Confirmer :", m_profConfirmPass);

    auto* btnPass = new QPushButton("Mettre à jour", grpPass);
    btnPass->setObjectName("primaryBtn");
    btnPass->setCursor(Qt::PointingHandCursor);
    connect(btnPass, &QPushButton::clicked, this, &MainWindow::changePassword);
    fPass->addRow("", btnPass);

    row->addWidget(grpInfo, 1);
    row->addWidget(grpPass, 1);
    lay->addLayout(row);
    lay->addStretch();
    return page;
}

// ============================================================
// Data Loaders
// ============================================================

void MainWindow::loadDashboard()
{
    m_api->get("dashboard", [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        const QJsonObject obj = data.toObject();

        if (isMember()) {
            const QJsonValue msVal = obj.value("current_membership");
            if (msVal.isObject()) {
                const QJsonObject ms = msVal.toObject();
                const QString st = ms.value("status").toString();
                const int daysLeft = jInt(ms.value("days_remaining"));
                const int dur = std::max(1, jInt(ms.value("duration_days")));
                m_memHeroPlan->setText(ms.value("plan_name").toString());
                m_memHeroStatus->setText(formatStatusFR(st).toUpper());
                m_memHeroStatus->setStyleSheet(
                    QString("background-color: %1; color: #0b1220; border-radius: 8px; padding: 3px 10px; font-size: 11px; font-weight: 800;")
                        .arg(statusColor(st).name())
                );
                m_memHeroDates->setText(QString("Du %1  au  %2")
                                            .arg(formatDateFR(ms.value("start_date").toString()),
                                                 formatDateFR(ms.value("end_date").toString())));
                const int pct = st == "active" ? std::clamp((daysLeft * 100) / dur, 0, 100) : 0;
                m_memHeroProgress->setValue(pct);
                m_memHeroDays->setText(st == "active"
                                           ? QString("%1 jour(s) restant(s)").arg(std::max(0, daysLeft))
                                           : QString("Abonnement %1").arg(formatStatusFR(st).toLower()));
            } else {
                m_memHeroPlan->setText("Aucun abonnement");
                m_memHeroStatus->setText("INACTIF");
                m_memHeroDates->setText("Contactez l'accueil pour activer une formule.");
                m_memHeroProgress->setValue(0);
                m_memHeroDays->setText("");
            }

            m_memUpcomingVal->setText(QString::number(jInt(obj.value("upcoming_count"))));
            m_memAttendedVal->setText(QString::number(jInt(obj.value("attended_count"))));

            const QJsonArray sessions = obj.value("upcoming_sessions").toArray();
            m_memDashTable->setRowCount(0);
            for (const auto& v : sessions) {
                const QJsonObject s = v.toObject();
                const int r = m_memDashTable->rowCount();
                m_memDashTable->insertRow(r);
                m_memDashTable->setItem(r, 0, makeItem(s.value("sport").toString()));
                m_memDashTable->setItem(r, 1, makeItem(formatDateFR(s.value("session_date").toString()), Qt::AlignCenter));
                m_memDashTable->setItem(r, 2, makeItem(formatTimeShort(s.value("session_time").toString()), Qt::AlignCenter));
                m_memDashTable->setItem(r, 3, makeItem(s.value("room").toString()));
                m_memDashTable->setItem(r, 4, makeItem(s.value("coach_name").toString().trimmed()));
                m_memDashTable->setItem(r, 5, makeItem(formatStatusFR(s.value("type").toString()), Qt::AlignCenter));
            }
            return;
        }

        // Staff dashboard
        m_dashCard1Val->setText(QString::number(jInt(obj.value("total_members"))));
        m_dashCard2Val->setText(QString::number(jInt(obj.value("active_memberships"))));
        if (isAdmin()) {
            m_dashCard3Val->setText(QString::number(jInt(obj.value("active_employees"))));
            m_dashCard4Val->setText(QString::number(jInt(obj.value("upcoming_sessions"))));
            m_dashCard5Val->setText(money(jDouble(obj.value("total_revenue"))));
        } else {
            m_dashCard3Val->setText(QString::number(jInt(obj.value("expiring_soon"))));
            m_dashCard4Val->setText(QString::number(jInt(obj.value("today_sessions"))));
            m_dashCard5Val->setText(QString::number(jInt(obj.value("confirmed_reservations"))));
        }

        const QJsonArray nextSessions = obj.value("next_sessions").toArray();
        m_dashLeftTable->setRowCount(0);
        for (const auto& v : nextSessions) {
            const QJsonObject s = v.toObject();
            const int r = m_dashLeftTable->rowCount();
            m_dashLeftTable->insertRow(r);
            m_dashLeftTable->setItem(r, 0, makeItem(s.value("sport").toString()));
            m_dashLeftTable->setItem(r, 1, makeItem(formatDateFR(s.value("session_date").toString()), Qt::AlignCenter));
            m_dashLeftTable->setItem(r, 2, makeItem(formatTimeShort(s.value("session_time").toString()), Qt::AlignCenter));
            m_dashLeftTable->setItem(r, 3, makeItem(QString("%1 / %2").arg(jInt(s.value("booked_count"))).arg(jInt(s.value("capacity"))), Qt::AlignCenter));
        }

        m_dashRightTable->setRowCount(0);
        if (isAdmin()) {
            const QJsonArray pays = obj.value("recent_payments").toArray();
            for (const auto& v : pays) {
                const QJsonObject p = v.toObject();
                const int r = m_dashRightTable->rowCount();
                m_dashRightTable->insertRow(r);
                m_dashRightTable->setItem(r, 0, makeItem(p.value("member_name").toString()));
                m_dashRightTable->setItem(r, 1, makeItem(money(jDouble(p.value("amount"))), Qt::AlignCenter));
                m_dashRightTable->setItem(r, 2, makeItem(formatStatusFR(p.value("method").toString()), Qt::AlignCenter));
                m_dashRightTable->setItem(r, 3, makeItem(formatDateFR(p.value("paid_at").toString()), Qt::AlignCenter));
            }
        } else {
            const QJsonArray exps = obj.value("expiring_list").toArray();
            for (const auto& v : exps) {
                const QJsonObject e = v.toObject();
                const int r = m_dashRightTable->rowCount();
                m_dashRightTable->insertRow(r);
                m_dashRightTable->setItem(r, 0, makeItem(e.value("member_name").toString()));
                m_dashRightTable->setItem(r, 1, makeItem(e.value("plan_name").toString(), Qt::AlignCenter));
                m_dashRightTable->setItem(r, 2, makeItem(formatDateFR(e.value("end_date").toString()), Qt::AlignCenter));
                auto* daysItem = makeItem(QString("%1 j").arg(jInt(e.value("days_remaining"))), Qt::AlignCenter);
                daysItem->setForeground(QColor("#fbbf24"));
                m_dashRightTable->setItem(r, 3, daysItem);
            }
        }
    });
}

void MainWindow::loadEmployees()
{
    QUrlQuery q;
    if (m_empSearch && !m_empSearch->text().trimmed().isEmpty()) {
        q.addQueryItem("q", m_empSearch->text().trimmed());
    }
    m_api->get("employees", q, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_cachedEmployees = data.toArray();
        m_empTable->setRowCount(0);
        for (const auto& v : m_cachedEmployees) {
            const QJsonObject e = v.toObject();
            const int r = m_empTable->rowCount();
            const int id = jInt(e.value("id"));
            m_empTable->insertRow(r);
            m_empTable->setItem(r, 0, makeItem(QString::number(id), Qt::AlignCenter, id));
            m_empTable->setItem(r, 1, makeItem(e.value("username").toString()));
            m_empTable->setItem(r, 2, makeItem(e.value("first_name").toString() + " " + e.value("last_name").toString()));
            m_empTable->setItem(r, 3, makeItem(e.value("position").toString()));
            m_empTable->setItem(r, 4, makeItem(e.value("email").toString()));
            m_empTable->setItem(r, 5, makeItem(e.value("phone").toString()));
            m_empTable->setItem(r, 6, makeItem(formatDateFR(e.value("hire_date").toString()), Qt::AlignCenter));
            m_empTable->setItem(r, 7, makeItem(money(jDouble(e.value("salary"))), Qt::AlignRight | Qt::AlignVCenter));
            m_empTable->setItem(r, 8, makeStatusItem(e.value("status").toString()));
        }
    });
}

void MainWindow::loadMembers()
{
    QUrlQuery q;
    if (m_memSearch && !m_memSearch->text().trimmed().isEmpty()) {
        q.addQueryItem("q", m_memSearch->text().trimmed());
    }
    m_api->get("members", q, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_cachedMembers = data.toArray();
        m_memTable->setRowCount(0);
        for (const auto& v : m_cachedMembers) {
            const QJsonObject m = v.toObject();
            const int r = m_memTable->rowCount();
            const int id = jInt(m.value("id"));
            m_memTable->insertRow(r);
            m_memTable->setItem(r, 0, makeItem(QString::number(id), Qt::AlignCenter, id));
            m_memTable->setItem(r, 1, makeItem(m.value("username").toString()));
            m_memTable->setItem(r, 2, makeItem(m.value("first_name").toString() + " " + m.value("last_name").toString()));
            m_memTable->setItem(r, 3, makeItem(m.value("age").isNull() ? "-" : QString::number(jInt(m.value("age"))), Qt::AlignCenter));
            m_memTable->setItem(r, 4, makeItem(m.value("phone").toString()));
            m_memTable->setItem(r, 5, makeItem(formatDateFR(m.value("registration_date").toString()), Qt::AlignCenter));
            m_memTable->setItem(r, 6, makeItem(m.value("plan_name").toString().isEmpty() ? "-" : m.value("plan_name").toString(), Qt::AlignCenter));
            m_memTable->setItem(r, 7, makeItem(formatDateFR(m.value("membership_end").toString()), Qt::AlignCenter));
            const QString st = m.value("membership_status").toString();
            m_memTable->setItem(r, 8, st.isEmpty() ? makeItem("Aucun", Qt::AlignCenter) : makeStatusItem(st));
        }
    });
}

void MainWindow::loadPlans()
{
    m_api->get("plans", [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_cachedPlans = data.toArray();
        if (!m_planTable) return;
        m_planTable->setRowCount(0);
        for (const auto& v : m_cachedPlans) {
            const QJsonObject p = v.toObject();
            const int r = m_planTable->rowCount();
            const int id = jInt(p.value("id"));
            m_planTable->insertRow(r);
            m_planTable->setItem(r, 0, makeItem(QString::number(id), Qt::AlignCenter, id));
            m_planTable->setItem(r, 1, makeItem(p.value("name").toString()));
            m_planTable->setItem(r, 2, makeItem(QString::number(jInt(p.value("duration_days"))), Qt::AlignCenter));
            m_planTable->setItem(r, 3, makeItem(money(jDouble(p.value("price"))), Qt::AlignRight | Qt::AlignVCenter));
            m_planTable->setItem(r, 4, makeItem(p.value("description").toString()));
            m_planTable->setItem(r, 5, makeItem(jInt(p.value("is_active")) == 1 ? "Oui" : "Non", Qt::AlignCenter));
        }
    });
}

void MainWindow::loadMemberships()
{
    QUrlQuery q;
    if (m_msStatusFilter) q.addQueryItem("status", m_msStatusFilter->currentData().toString());
    m_api->get("memberships", q, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_msTable->setRowCount(0);
        for (const auto& v : data.toArray()) {
            const QJsonObject ms = v.toObject();
            const int r = m_msTable->rowCount();
            const int id = jInt(ms.value("id"));
            const int days = jInt(ms.value("days_remaining"));
            m_msTable->insertRow(r);
            m_msTable->setItem(r, 0, makeItem(QString::number(id), Qt::AlignCenter, id));
            m_msTable->setItem(r, 1, makeItem(ms.value("member_name").toString()));
            m_msTable->setItem(r, 2, makeItem(ms.value("plan_name").toString(), Qt::AlignCenter));
            m_msTable->setItem(r, 3, makeItem(formatDateFR(ms.value("start_date").toString()), Qt::AlignCenter));
            m_msTable->setItem(r, 4, makeItem(formatDateFR(ms.value("end_date").toString()), Qt::AlignCenter));
            m_msTable->setItem(r, 5, makeItem(days > 0 ? QString("%1 j").arg(days) : "0 j", Qt::AlignCenter));
            m_msTable->setItem(r, 6, makeItem(money(jDouble(ms.value("price_paid"))), Qt::AlignRight | Qt::AlignVCenter));
            m_msTable->setItem(r, 7, makeStatusItem(ms.value("status").toString()));
        }
    });
}

void MainWindow::loadSessions()
{
    QUrlQuery q;
    if (m_sessSearch && !m_sessSearch->text().trimmed().isEmpty())
        q.addQueryItem("q", m_sessSearch->text().trimmed());
    if (m_sessTypeFilter)
        q.addQueryItem("type", m_sessTypeFilter->currentData().toString());
    m_api->get("sessions", q, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_cachedSessions = data.toArray();
        m_sessTable->setRowCount(0);
        for (const auto& v : m_cachedSessions) {
            const QJsonObject s = v.toObject();
            const int r = m_sessTable->rowCount();
            const int id = jInt(s.value("id"));
            const int booked = jInt(s.value("booked_count"));
            const int cap = jInt(s.value("capacity"));
            m_sessTable->insertRow(r);
            m_sessTable->setItem(r, 0, makeItem(QString::number(id), Qt::AlignCenter, id));
            m_sessTable->setItem(r, 1, makeItem(s.value("sport").toString()));
            m_sessTable->setItem(r, 2, makeItem(formatDateFR(s.value("session_date").toString()), Qt::AlignCenter));
            m_sessTable->setItem(r, 3, makeItem(formatTimeShort(s.value("session_time").toString()), Qt::AlignCenter));
            m_sessTable->setItem(r, 4, makeItem(QString("%1 min").arg(jInt(s.value("duration_minutes"))), Qt::AlignCenter));
            m_sessTable->setItem(r, 5, makeItem(s.value("room").toString()));
            m_sessTable->setItem(r, 6, makeItem(s.value("coach_name").toString().isEmpty() ? "-" : s.value("coach_name").toString()));
            m_sessTable->setItem(r, 7, makeItem(formatStatusFR(s.value("type").toString()), Qt::AlignCenter));
            auto* pl = makeItem(QString("%1 / %2").arg(booked).arg(cap), Qt::AlignCenter);
            if (booked >= cap) pl->setForeground(QColor("#f87171"));
            m_sessTable->setItem(r, 8, pl);
            m_sessTable->setItem(r, 9, makeStatusItem(s.value("status").toString()));
        }
    });
}

void MainWindow::loadReservations()
{
    QUrlQuery q;
    if (m_resStatusFilter) q.addQueryItem("status", m_resStatusFilter->currentData().toString());
    m_api->get("reservations", q, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_resTable->setRowCount(0);
        for (const auto& v : data.toArray()) {
            const QJsonObject res = v.toObject();
            const int r = m_resTable->rowCount();
            const int id = jInt(res.value("id"));
            m_resTable->insertRow(r);
            m_resTable->setItem(r, 0, makeItem(QString::number(id), Qt::AlignCenter, id));
            m_resTable->setItem(r, 1, makeItem(res.value("member_name").toString()));
            m_resTable->setItem(r, 2, makeItem(res.value("sport").toString()));
            m_resTable->setItem(r, 3, makeItem(formatDateFR(res.value("session_date").toString()), Qt::AlignCenter));
            m_resTable->setItem(r, 4, makeItem(formatTimeShort(res.value("session_time").toString()), Qt::AlignCenter));
            m_resTable->setItem(r, 5, makeItem(res.value("room").toString()));
            m_resTable->setItem(r, 6, makeItem(formatStatusFR(res.value("type").toString()), Qt::AlignCenter));
            m_resTable->setItem(r, 7, makeStatusItem(res.value("status").toString()));
        }
    });
}

void MainWindow::loadPayments()
{
    QUrlQuery q;
    if (m_payMethodFilter) q.addQueryItem("method", m_payMethodFilter->currentData().toString());
    m_api->get("payments", q, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_payTable->setRowCount(0);
        double total = 0.0;
        for (const auto& v : data.toArray()) {
            const QJsonObject p = v.toObject();
            const double amt = jDouble(p.value("amount"));
            total += amt;
            const int r = m_payTable->rowCount();
            m_payTable->insertRow(r);
            m_payTable->setItem(r, 0, makeItem(QString::number(jInt(p.value("id"))), Qt::AlignCenter));
            m_payTable->setItem(r, 1, makeItem(p.value("member_name").toString()));
            m_payTable->setItem(r, 2, makeItem(p.value("plan_name").toString(), Qt::AlignCenter));
            m_payTable->setItem(r, 3, makeItem(money(amt), Qt::AlignRight | Qt::AlignVCenter));
            m_payTable->setItem(r, 4, makeItem(formatStatusFR(p.value("method").toString()), Qt::AlignCenter));
            m_payTable->setItem(r, 5, makeItem(formatDateFR(p.value("paid_at").toString()), Qt::AlignCenter));
            m_payTable->setItem(r, 6, makeItem(p.value("recorded_by_name").toString()));
        }
        m_payTotalLabel->setText("Total : " + money(total));
    });
}

void MainWindow::loadMyMembership()
{
    m_api->get("memberships", [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        const QJsonArray arr = data.toArray();
        m_myMsHistoryTable->setRowCount(0);
        QJsonObject featured;
        for (const auto& v : arr) {
            const QJsonObject ms = v.toObject();
            if (featured.isEmpty() || (featured.value("status").toString() != "active" && ms.value("status").toString() == "active")) {
                featured = ms;
            }
            const int r = m_myMsHistoryTable->rowCount();
            m_myMsHistoryTable->insertRow(r);
            m_myMsHistoryTable->setItem(r, 0, makeItem(QString::number(jInt(ms.value("id"))), Qt::AlignCenter));
            m_myMsHistoryTable->setItem(r, 1, makeItem(ms.value("plan_name").toString()));
            m_myMsHistoryTable->setItem(r, 2, makeItem(formatDateFR(ms.value("start_date").toString()), Qt::AlignCenter));
            m_myMsHistoryTable->setItem(r, 3, makeItem(formatDateFR(ms.value("end_date").toString()), Qt::AlignCenter));
            m_myMsHistoryTable->setItem(r, 4, makeItem(money(jDouble(ms.value("price_paid"))), Qt::AlignRight | Qt::AlignVCenter));
            m_myMsHistoryTable->setItem(r, 5, makeStatusItem(ms.value("status").toString()));
        }
        if (!featured.isEmpty()) {
            const QString st = featured.value("status").toString();
            const int days = jInt(featured.value("days_remaining"));
            const int dur = std::max(1, jInt(featured.value("duration_days")));
            m_myMsPlan->setText(featured.value("plan_name").toString());
            m_myMsStatus->setText(formatStatusFR(st).toUpper());
            m_myMsStatus->setStyleSheet(
                QString("background-color: %1; color: #0b1220; border-radius: 8px; padding: 3px 10px; font-weight: 800;")
                    .arg(statusColor(st).name())
            );
            m_myMsRange->setText(QString("Début : %1   •   Fin : %2   •   Prix : %3")
                                     .arg(formatDateFR(featured.value("start_date").toString()),
                                          formatDateFR(featured.value("end_date").toString()),
                                          money(jDouble(featured.value("price_paid")))));
            m_myMsProgress->setValue(st == "active" ? std::clamp((days * 100) / dur, 0, 100) : 0);
            m_myMsDays->setText(st == "active"
                                    ? QString("%1 jour(s) restant(s) sur %2").arg(std::max(0, days)).arg(dur)
                                    : QString("Abonnement %1").arg(formatStatusFR(st).toLower()));
        } else {
            m_myMsPlan->setText("Aucun abonnement");
            m_myMsStatus->setText("AUCUN");
            m_myMsRange->setText("Rendez-vous à l'accueil pour souscrire à une formule.");
            m_myMsProgress->setValue(0);
            m_myMsDays->setText("");
        }
    });

    m_api->get("payments", [this](bool ok, const QJsonValue& data, const QString&) {
        if (!ok) return;
        m_myPayHistoryTable->setRowCount(0);
        for (const auto& v : data.toArray()) {
            const QJsonObject p = v.toObject();
            const int r = m_myPayHistoryTable->rowCount();
            m_myPayHistoryTable->insertRow(r);
            m_myPayHistoryTable->setItem(r, 0, makeItem(QString::number(jInt(p.value("id"))), Qt::AlignCenter));
            m_myPayHistoryTable->setItem(r, 1, makeItem(p.value("plan_name").toString()));
            m_myPayHistoryTable->setItem(r, 2, makeItem(money(jDouble(p.value("amount"))), Qt::AlignRight | Qt::AlignVCenter));
            m_myPayHistoryTable->setItem(r, 3, makeItem(formatStatusFR(p.value("method").toString()), Qt::AlignCenter));
            m_myPayHistoryTable->setItem(r, 4, makeItem(formatDateFR(p.value("paid_at").toString()), Qt::AlignCenter));
        }
    });
}

void MainWindow::loadAvailableClasses()
{
    QUrlQuery q;
    q.addQueryItem("upcoming", "1");
    if (m_clsSearch && !m_clsSearch->text().trimmed().isEmpty())
        q.addQueryItem("q", m_clsSearch->text().trimmed());
    if (m_clsTypeFilter)
        q.addQueryItem("type", m_clsTypeFilter->currentData().toString());

    m_api->get("sessions", q, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_clsTable->setRowCount(0);
        for (const auto& v : data.toArray()) {
            const QJsonObject s = v.toObject();
            const int r = m_clsTable->rowCount();
            const int sid = jInt(s.value("id"));
            const int booked = jInt(s.value("booked_count"));
            const int cap = jInt(s.value("capacity"));
            const bool isFull = s.value("is_full").toBool();
            const int myResId = s.value("my_reservation_id").isNull() ? 0 : jInt(s.value("my_reservation_id"));

            m_clsTable->insertRow(r);
            m_clsTable->setItem(r, 0, makeItem(QString::number(sid), Qt::AlignCenter, sid));
            m_clsTable->setItem(r, 1, makeItem(s.value("sport").toString()));
            m_clsTable->setItem(r, 2, makeItem(formatDateFR(s.value("session_date").toString()), Qt::AlignCenter));
            m_clsTable->setItem(r, 3, makeItem(formatTimeShort(s.value("session_time").toString()), Qt::AlignCenter));
            m_clsTable->setItem(r, 4, makeItem(QString("%1 min").arg(jInt(s.value("duration_minutes"))), Qt::AlignCenter));
            m_clsTable->setItem(r, 5, makeItem(s.value("room").toString()));
            m_clsTable->setItem(r, 6, makeItem(s.value("coach_name").toString()));
            m_clsTable->setItem(r, 7, makeItem(formatStatusFR(s.value("type").toString()), Qt::AlignCenter));
            auto* pl = makeItem(QString("%1 / %2").arg(booked).arg(cap), Qt::AlignCenter);
            if (isFull) pl->setForeground(QColor("#f87171"));
            m_clsTable->setItem(r, 8, pl);

            auto* btn = new QPushButton();
            btn->setCursor(Qt::PointingHandCursor);
            if (myResId > 0) {
                btn->setText("Annuler");
                btn->setObjectName("dangerBtn");
                connect(btn, &QPushButton::clicked, this, [this, myResId]() { cancelReservationAsMember(myResId); });
            } else if (isFull) {
                btn->setText("Complet");
                btn->setEnabled(false);
            } else {
                btn->setText("S'inscrire");
                btn->setObjectName("successBtn");
                connect(btn, &QPushButton::clicked, this, [this, sid]() { reserveClassAsMember(sid); });
            }
            m_clsTable->setCellWidget(r, 9, btn);
        }
    });
}

void MainWindow::loadMyReservations()
{
    m_api->get("reservations", [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (!ok) { showStatus(msg, true); return; }
        m_myResTable->setRowCount(0);
        for (const auto& v : data.toArray()) {
            const QJsonObject res = v.toObject();
            const int r = m_myResTable->rowCount();
            const int id = jInt(res.value("id"));
            m_myResTable->insertRow(r);
            m_myResTable->setItem(r, 0, makeItem(QString::number(id), Qt::AlignCenter, id));
            m_myResTable->setItem(r, 1, makeItem(res.value("sport").toString()));
            m_myResTable->setItem(r, 2, makeItem(formatDateFR(res.value("session_date").toString()), Qt::AlignCenter));
            m_myResTable->setItem(r, 3, makeItem(formatTimeShort(res.value("session_time").toString()), Qt::AlignCenter));
            m_myResTable->setItem(r, 4, makeItem(res.value("room").toString()));
            m_myResTable->setItem(r, 5, makeItem(formatStatusFR(res.value("type").toString()), Qt::AlignCenter));
            m_myResTable->setItem(r, 6, makeStatusItem(res.value("status").toString()));
        }
    });
}

// ============================================================
// Dialogs & Actions
// ============================================================

void MainWindow::openEmployeeDialog(const QJsonObject& existing)
{
    const bool isEdit = !existing.isEmpty();
    QDialog dlg(this);
    dlg.setWindowTitle(isEdit ? "Modifier un employé" : "Nouvel employé");
    dlg.setMinimumWidth(420);

    auto* form = new QFormLayout(&dlg);
    auto* username = new QLineEdit(existing.value("username").toString(), &dlg);
    username->setEnabled(!isEdit);
    auto* password = new QLineEdit(&dlg);
    password->setEchoMode(QLineEdit::Password);
    password->setPlaceholderText("min 4 caractères");
    auto* first = new QLineEdit(existing.value("first_name").toString(), &dlg);
    auto* last = new QLineEdit(existing.value("last_name").toString(), &dlg);
    auto* email = new QLineEdit(existing.value("email").toString(), &dlg);
    auto* phone = new QLineEdit(existing.value("phone").toString(), &dlg);
    auto* position = new QLineEdit(existing.value("position").toString("Agent d'accueil"), &dlg);
    auto* hire = new QDateEdit(isEdit ? QDate::fromString(existing.value("hire_date").toString(), "yyyy-MM-dd") : QDate::currentDate(), &dlg);
    hire->setDisplayFormat("dd/MM/yyyy");
    hire->setCalendarPopup(true);
    auto* salary = new QDoubleSpinBox(&dlg);
    salary->setRange(0, 1000000);
    salary->setSuffix(" MAD");
    salary->setValue(jDouble(existing.value("salary")));
    auto* status = new QComboBox(&dlg);
    status->addItem("Actif", "active");
    status->addItem("En congé", "on_leave");
    status->addItem("Inactif / Terminé", "terminated");
    if (isEdit) {
        const int idx = status->findData(existing.value("status").toString());
        if (idx >= 0) status->setCurrentIndex(idx);
    }

    form->addRow("Identifiant :", username);
    if (!isEdit) form->addRow("Mot de passe :", password);
    form->addRow("Prénom :", first);
    form->addRow("Nom :", last);
    form->addRow("Email :", email);
    form->addRow("Téléphone :", phone);
    form->addRow("Poste :", position);
    form->addRow("Date d'embauche :", hire);
    form->addRow("Salaire :", salary);
    form->addRow("Statut :", status);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return;

    QJsonObject body;
    body["first_name"] = first->text().trimmed();
    body["last_name"] = last->text().trimmed();
    body["email"] = email->text().trimmed();
    body["phone"] = phone->text().trimmed();
    body["position"] = position->text().trimmed();
    body["hire_date"] = hire->date().toString("yyyy-MM-dd");
    body["salary"] = salary->value();
    body["status"] = status->currentData().toString();

    if (isEdit) {
        body["id"] = jInt(existing.value("id"));
        m_api->put("employees", body, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Employé mis à jour." : msg, !ok);
            if (ok) loadEmployees();
        });
    } else {
        body["username"] = username->text().trimmed();
        body["password"] = password->text();
        m_api->post("employees", body, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Employé ajouté." : msg, !ok);
            if (ok) loadEmployees();
        });
    }
}

void MainWindow::resetUserPasswordDialog(const QString& role, int userId, const QString& fullName)
{
    bool okInput = false;
    const QString pass = QInputDialog::getText(
        this,
        "Réinitialiser le mot de passe",
        QString("Nouveau mot de passe pour %1 :").arg(fullName),
        QLineEdit::Password,
        {},
        &okInput
    );
    if (!okInput || pass.isEmpty()) return;

    QJsonObject body;
    body["user_id"] = userId;
    body["new_password"] = pass;
    const QString route = (role == "employee") ? "employees/reset-password" : "members/reset-password";
    m_api->post(route, body, [this](bool ok, const QJsonValue&, const QString& msg) {
        showStatus(ok ? "Mot de passe réinitialisé." : msg, !ok);
    });
}

void MainWindow::openMemberDialog(const QJsonObject& existing)
{
    const bool isEdit = !existing.isEmpty();
    QDialog dlg(this);
    dlg.setWindowTitle(isEdit ? "Modifier un adhérent" : "Nouvel adhérent");
    dlg.setMinimumWidth(420);

    auto* form = new QFormLayout(&dlg);
    auto* username = new QLineEdit(existing.value("username").toString(), &dlg);
    username->setEnabled(!isEdit);
    auto* password = new QLineEdit(&dlg);
    password->setEchoMode(QLineEdit::Password);
    password->setPlaceholderText("min 4 caractères");
    auto* first = new QLineEdit(existing.value("first_name").toString(), &dlg);
    auto* last = new QLineEdit(existing.value("last_name").toString(), &dlg);
    auto* age = new QSpinBox(&dlg);
    age->setRange(1, 120);
    age->setValue(isEdit && !existing.value("age").isNull() ? jInt(existing.value("age")) : 20);
    auto* email = new QLineEdit(existing.value("email").toString(), &dlg);
    auto* phone = new QLineEdit(existing.value("phone").toString(), &dlg);
    auto* emergency = new QLineEdit(existing.value("emergency_contact").toString(), &dlg);
    auto* regDate = new QDateEdit(isEdit ? QDate::fromString(existing.value("registration_date").toString(), "yyyy-MM-dd") : QDate::currentDate(), &dlg);
    regDate->setDisplayFormat("dd/MM/yyyy");
    regDate->setCalendarPopup(true);

    form->addRow("Identifiant :", username);
    if (!isEdit) form->addRow("Mot de passe :", password);
    form->addRow("Prénom :", first);
    form->addRow("Nom :", last);
    form->addRow("Âge :", age);
    form->addRow("Email :", email);
    form->addRow("Téléphone :", phone);
    form->addRow("Contact d'urgence :", emergency);
    form->addRow("Date d'inscription :", regDate);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return;

    QJsonObject body;
    body["first_name"] = first->text().trimmed();
    body["last_name"] = last->text().trimmed();
    body["age"] = age->value();
    body["email"] = email->text().trimmed();
    body["phone"] = phone->text().trimmed();
    body["emergency_contact"] = emergency->text().trimmed();
    body["registration_date"] = regDate->date().toString("yyyy-MM-dd");

    if (isEdit) {
        body["id"] = jInt(existing.value("id"));
        m_api->put("members", body, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Adhérent mis à jour." : msg, !ok);
            if (ok) loadMembers();
        });
    } else {
        body["username"] = username->text().trimmed();
        body["password"] = password->text();
        m_api->post("members", body, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Adhérent ajouté." : msg, !ok);
            if (ok) loadMembers();
        });
    }
}

void MainWindow::openMemberHistoryDialog(int memberId, const QString& fullName)
{
    auto* dlg = new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle("Historique : " + fullName);
    dlg->resize(760, 480);

    auto* lay = new QVBoxLayout(dlg);
    auto* tabs = new QTabWidget(dlg);
    auto* tMs = makeTable({"Formule", "Début", "Fin", "Prix payé", "Statut"});
    tMs->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    auto* tPay = makeTable({"Formule", "Montant", "Méthode", "Date"});
    tPay->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    auto* tRes = makeTable({"Sport", "Date", "Heure", "Type", "Statut"});
    tRes->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tabs->addTab(tMs, "Abonnements");
    tabs->addTab(tPay, "Paiements");
    tabs->addTab(tRes, "Réservations");
    lay->addWidget(tabs, 1);

    QUrlQuery q;
    q.addQueryItem("member_id", QString::number(memberId));

    m_api->get("memberships", q, [tMs](bool ok, const QJsonValue& data, const QString&) {
        if (!ok) return;
        for (const auto& v : data.toArray()) {
            const QJsonObject ms = v.toObject();
            const int r = tMs->rowCount();
            tMs->insertRow(r);
            tMs->setItem(r, 0, makeItem(ms.value("plan_name").toString()));
            tMs->setItem(r, 1, makeItem(formatDateFR(ms.value("start_date").toString()), Qt::AlignCenter));
            tMs->setItem(r, 2, makeItem(formatDateFR(ms.value("end_date").toString()), Qt::AlignCenter));
            tMs->setItem(r, 3, makeItem(money(jDouble(ms.value("price_paid"))), Qt::AlignRight | Qt::AlignVCenter));
            tMs->setItem(r, 4, makeStatusItem(ms.value("status").toString()));
        }
    });
    m_api->get("payments", q, [tPay](bool ok, const QJsonValue& data, const QString&) {
        if (!ok) return;
        for (const auto& v : data.toArray()) {
            const QJsonObject p = v.toObject();
            const int r = tPay->rowCount();
            tPay->insertRow(r);
            tPay->setItem(r, 0, makeItem(p.value("plan_name").toString()));
            tPay->setItem(r, 1, makeItem(money(jDouble(p.value("amount"))), Qt::AlignRight | Qt::AlignVCenter));
            tPay->setItem(r, 2, makeItem(formatStatusFR(p.value("method").toString()), Qt::AlignCenter));
            tPay->setItem(r, 3, makeItem(formatDateFR(p.value("paid_at").toString()), Qt::AlignCenter));
        }
    });
    m_api->get("reservations", q, [tRes](bool ok, const QJsonValue& data, const QString&) {
        if (!ok) return;
        for (const auto& v : data.toArray()) {
            const QJsonObject res = v.toObject();
            const int r = tRes->rowCount();
            tRes->insertRow(r);
            tRes->setItem(r, 0, makeItem(res.value("sport").toString()));
            tRes->setItem(r, 1, makeItem(formatDateFR(res.value("session_date").toString()), Qt::AlignCenter));
            tRes->setItem(r, 2, makeItem(formatTimeShort(res.value("session_time").toString()), Qt::AlignCenter));
            tRes->setItem(r, 3, makeItem(formatStatusFR(res.value("type").toString()), Qt::AlignCenter));
            tRes->setItem(r, 4, makeStatusItem(res.value("status").toString()));
        }
    });

    dlg->show();
}

void MainWindow::openAssignMembershipDialog(int preselectedMemberId)
{
    if (m_cachedPlans.isEmpty() || m_cachedMembers.isEmpty()) {
        preloadCoachesAndPlans();
        QMessageBox::information(this, "Chargement", "Chargement des formules et adhérents en cours. Réessayez dans un instant.");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Abonner / Renouveler un adhérent");
    dlg.setMinimumWidth(420);

    auto* form = new QFormLayout(&dlg);
    auto* cmbMem = new QComboBox(&dlg);
    for (const auto& v : m_cachedMembers) {
        const QJsonObject m = v.toObject();
        cmbMem->addItem(m.value("first_name").toString() + " " + m.value("last_name").toString(), jInt(m.value("id")));
    }
    if (preselectedMemberId > 0) {
        const int idx = cmbMem->findData(preselectedMemberId);
        if (idx >= 0) cmbMem->setCurrentIndex(idx);
    }

    auto* cmbPlan = new QComboBox(&dlg);
    auto* price = new QDoubleSpinBox(&dlg);
    price->setRange(0, 100000);
    price->setSuffix(" MAD");

    for (const auto& v : m_cachedPlans) {
        const QJsonObject p = v.toObject();
        if (jInt(p.value("is_active")) != 1) continue;
        cmbPlan->addItem(QString("%1 (%2 j - %3)")
                             .arg(p.value("name").toString())
                             .arg(jInt(p.value("duration_days")))
                             .arg(money(jDouble(p.value("price")))),
                         jInt(p.value("id")));
    }
    auto syncPrice = [&]() {
        const int pid = cmbPlan->currentData().toInt();
        for (const auto& v : m_cachedPlans) {
            if (jInt(v.toObject().value("id")) == pid) {
                price->setValue(jDouble(v.toObject().value("price")));
                break;
            }
        }
    };
    connect(cmbPlan, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, syncPrice);
    syncPrice();

    auto* start = new QDateEdit(QDate::currentDate(), &dlg);
    start->setDisplayFormat("dd/MM/yyyy");
    start->setCalendarPopup(true);

    auto* payMethod = new QComboBox(&dlg);
    payMethod->addItem("Espèces", "cash");
    payMethod->addItem("Carte", "card");
    payMethod->addItem("Virement", "transfer");

    form->addRow("Adhérent :", cmbMem);
    form->addRow("Formule :", cmbPlan);
    form->addRow("Date de début :", start);
    form->addRow("Montant payé :", price);
    form->addRow("Méthode :", payMethod);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return;

    QJsonObject body;
    body["member_id"] = cmbMem->currentData().toInt();
    body["plan_id"] = cmbPlan->currentData().toInt();
    body["start_date"] = start->date().toString("yyyy-MM-dd");
    body["price_paid"] = price->value();
    body["payment_method"] = payMethod->currentData().toString();
    body["record_payment"] = true;

    m_api->post("memberships", body, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (ok) {
            const QString end = formatDateFR(data.toObject().value("end_date").toString());
            showStatus("Abonnement activé jusqu'au " + end + ".");
            refreshCurrentPage();
        } else {
            showStatus(msg, true);
        }
    });
}

void MainWindow::updateMembershipStatus(int membershipId, const QString& newStatus)
{
    QJsonObject body;
    body["id"] = membershipId;
    body["status"] = newStatus;
    m_api->put("memberships", body, [this](bool ok, const QJsonValue&, const QString& msg) {
        showStatus(ok ? "Statut mis à jour." : msg, !ok);
        if (ok) loadMemberships();
    });
}

void MainWindow::openPlanDialog(const QJsonObject& existing)
{
    const bool isEdit = !existing.isEmpty();
    QDialog dlg(this);
    dlg.setWindowTitle(isEdit ? "Modifier une formule" : "Nouvelle formule");
    dlg.setMinimumWidth(400);

    auto* form = new QFormLayout(&dlg);
    auto* name = new QLineEdit(existing.value("name").toString(), &dlg);
    auto* days = new QSpinBox(&dlg);
    days->setRange(1, 3650);
    days->setValue(isEdit ? jInt(existing.value("duration_days")) : 30);
    auto* price = new QDoubleSpinBox(&dlg);
    price->setRange(0, 100000);
    price->setSuffix(" MAD");
    price->setValue(isEdit ? jDouble(existing.value("price")) : 250.0);
    auto* desc = new QPlainTextEdit(existing.value("description").toString(), &dlg);
    desc->setMaximumHeight(80);
    auto* active = new QComboBox(&dlg);
    active->addItem("Oui", 1);
    active->addItem("Non", 0);
    if (isEdit) active->setCurrentIndex(jInt(existing.value("is_active")) == 1 ? 0 : 1);

    form->addRow("Nom :", name);
    form->addRow("Durée (jours) :", days);
    form->addRow("Prix :", price);
    form->addRow("Description :", desc);
    form->addRow("Active :", active);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return;

    QJsonObject body;
    body["name"] = name->text().trimmed();
    body["duration_days"] = days->value();
    body["price"] = price->value();
    body["description"] = desc->toPlainText().trimmed();
    body["is_active"] = active->currentData().toInt();

    if (isEdit) {
        body["id"] = jInt(existing.value("id"));
        m_api->put("plans", body, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Formule mise à jour." : msg, !ok);
            if (ok) loadPlans();
        });
    } else {
        m_api->post("plans", body, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Formule ajoutée." : msg, !ok);
            if (ok) loadPlans();
        });
    }
}

void MainWindow::openSessionDialog(const QJsonObject& existing)
{
    const bool isEdit = !existing.isEmpty();
    QDialog dlg(this);
    dlg.setWindowTitle(isEdit ? "Modifier la séance" : "Nouvelle séance");
    dlg.setMinimumWidth(420);

    auto* form = new QFormLayout(&dlg);
    auto* sport = new QLineEdit(existing.value("sport").toString(), &dlg);
    auto* date = new QDateEdit(isEdit ? QDate::fromString(existing.value("session_date").toString(), "yyyy-MM-dd") : QDate::currentDate(), &dlg);
    date->setDisplayFormat("dd/MM/yyyy");
    date->setCalendarPopup(true);
    auto* time = new QTimeEdit(isEdit ? QTime::fromString(formatTimeShort(existing.value("session_time").toString()), "HH:mm") : QTime(18, 0), &dlg);
    time->setDisplayFormat("HH:mm");
    auto* dur = new QSpinBox(&dlg);
    dur->setRange(15, 360);
    dur->setSuffix(" min");
    dur->setValue(isEdit ? jInt(existing.value("duration_minutes")) : 60);
    auto* room = new QLineEdit(existing.value("room").toString("Salle Principale"), &dlg);
    auto* type = new QComboBox(&dlg);
    type->addItem("Collective", "collective");
    type->addItem("Individuelle", "individuelle");
    if (isEdit && existing.value("type").toString() == "individuelle") type->setCurrentIndex(1);

    auto* cap = new QSpinBox(&dlg);
    cap->setRange(1, 500);
    cap->setValue(isEdit ? jInt(existing.value("capacity")) : 12);

    auto syncCap = [&]() {
        const bool indiv = type->currentData().toString() == "individuelle";
        cap->setEnabled(!indiv);
        if (indiv) cap->setValue(1);
    };
    connect(type, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, syncCap);
    syncCap();

    auto* coach = new QComboBox(&dlg);
    coach->addItem("Aucun coach assigné", 0);
    for (const auto& v : m_cachedEmployees) {
        const QJsonObject e = v.toObject();
        coach->addItem(e.value("first_name").toString() + " " + e.value("last_name").toString(), jInt(e.value("id")));
    }
    if (isEdit && !existing.value("coach_id").isNull()) {
        const int idx = coach->findData(jInt(existing.value("coach_id")));
        if (idx >= 0) coach->setCurrentIndex(idx);
    }

    auto* status = new QComboBox(&dlg);
    status->addItem("Planifiée", "scheduled");
    status->addItem("Terminée", "completed");
    status->addItem("Annulée", "cancelled");
    if (isEdit) {
        const int idx = status->findData(existing.value("status").toString());
        if (idx >= 0) status->setCurrentIndex(idx);
    }

    form->addRow("Sport :", sport);
    form->addRow("Date :", date);
    form->addRow("Heure :", time);
    form->addRow("Durée :", dur);
    form->addRow("Salle :", room);
    if (isAdmin()) form->addRow("Coach :", coach);
    form->addRow("Type :", type);
    form->addRow("Capacité :", cap);
    form->addRow("Statut :", status);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return;

    QJsonObject body;
    body["sport"] = sport->text().trimmed();
    body["session_date"] = date->date().toString("yyyy-MM-dd");
    body["session_time"] = time->time().toString("HH:mm:ss");
    body["duration_minutes"] = dur->value();
    body["room"] = room->text().trimmed();
    body["type"] = type->currentData().toString();
    body["capacity"] = cap->value();
    body["status"] = status->currentData().toString();
    if (isAdmin() && coach->currentData().toInt() > 0) {
        body["coach_id"] = coach->currentData().toInt();
    } else if (isEdit && !existing.value("coach_id").isNull()) {
        body["coach_id"] = jInt(existing.value("coach_id"));
    }

    if (isEdit) {
        body["id"] = jInt(existing.value("id"));
        m_api->put("sessions", body, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Séance mise à jour." : msg, !ok);
            if (ok) loadSessions();
        });
    } else {
        m_api->post("sessions", body, [this](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Séance ajoutée." : msg, !ok);
            if (ok) loadSessions();
        });
    }
}

void MainWindow::openSessionRosterDialog(int sessionId, const QString& title)
{
    auto* dlg = new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle("Inscrits & Présences : " + title);
    dlg->resize(640, 420);

    auto* lay = new QVBoxLayout(dlg);
    auto* table = makeTable({"ID Rés.", "Adhérent", "Statut"});
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    lay->addWidget(table, 1);

    auto reloadRoster = [this, sessionId, table]() {
        QUrlQuery q;
        q.addQueryItem("session_id", QString::number(sessionId));
        m_api->get("reservations", q, [table](bool ok, const QJsonValue& data, const QString&) {
            if (!ok) return;
            table->setRowCount(0);
            for (const auto& v : data.toArray()) {
                const QJsonObject res = v.toObject();
                const int r = table->rowCount();
                const int id = jInt(res.value("id"));
                table->insertRow(r);
                table->setItem(r, 0, makeItem(QString::number(id), Qt::AlignCenter, id));
                table->setItem(r, 1, makeItem(res.value("member_name").toString()));
                table->setItem(r, 2, makeStatusItem(res.value("status").toString()));
            }
        });
    };

    auto* bar = new QHBoxLayout();
    auto* btnAtt = new QPushButton("Présent", dlg);
    btnAtt->setObjectName("successBtn");
    auto* btnNo = new QPushButton("Absent", dlg);
    auto* btnCan = new QPushButton("Annuler", dlg);
    btnCan->setObjectName("dangerBtn");

    auto setSt = [this, table, reloadRoster](const QString& st) {
        const int id = selectedRowId(table);
        if (id <= 0) return;
        QJsonObject body;
        body["id"] = id;
        body["status"] = st;
        m_api->put("reservations", body, [this, reloadRoster](bool ok, const QJsonValue&, const QString& msg) {
            showStatus(ok ? "Présence enregistrée." : msg, !ok);
            if (ok) { reloadRoster(); loadSessions(); }
        });
    };
    connect(btnAtt, &QPushButton::clicked, dlg, [setSt]() { setSt("attended"); });
    connect(btnNo, &QPushButton::clicked, dlg, [setSt]() { setSt("no_show"); });
    connect(btnCan, &QPushButton::clicked, dlg, [setSt]() { setSt("cancelled"); });

    bar->addStretch();
    bar->addWidget(btnAtt);
    bar->addWidget(btnNo);
    bar->addWidget(btnCan);
    lay->addLayout(bar);

    reloadRoster();
    dlg->show();
}

void MainWindow::openNewReservationDialog()
{
    if (m_cachedMembers.isEmpty() || m_cachedSessions.isEmpty()) {
        preloadCoachesAndPlans();
        QMessageBox::information(this, "Chargement", "Chargement des données en cours. Réessayez dans un instant.");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Nouvelle réservation");
    dlg.setMinimumWidth(460);

    auto* form = new QFormLayout(&dlg);
    auto* cmbMem = new QComboBox(&dlg);
    for (const auto& v : m_cachedMembers) {
        const QJsonObject m = v.toObject();
        cmbMem->addItem(m.value("first_name").toString() + " " + m.value("last_name").toString(), jInt(m.value("id")));
    }

    auto* cmbSess = new QComboBox(&dlg);
    for (const auto& v : m_cachedSessions) {
        const QJsonObject s = v.toObject();
        if (s.value("status").toString() != "scheduled") continue;
        cmbSess->addItem(QString("%1 - %2 à %3 (%4/%5)")
                             .arg(s.value("sport").toString(),
                                  formatDateFR(s.value("session_date").toString()),
                                  formatTimeShort(s.value("session_time").toString()))
                             .arg(jInt(s.value("booked_count")))
                             .arg(jInt(s.value("capacity"))),
                         jInt(s.value("id")));
    }

    form->addRow("Adhérent :", cmbMem);
    form->addRow("Séance :", cmbSess);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(btns);

    if (dlg.exec() != QDialog::Accepted) return;

    QJsonObject body;
    body["member_id"] = cmbMem->currentData().toInt();
    body["session_id"] = cmbSess->currentData().toInt();
    m_api->post("reservations", body, [this](bool ok, const QJsonValue&, const QString& msg) {
        showStatus(ok ? "Réservation ajoutée." : msg, !ok);
        if (ok) loadReservations();
    });
}

void MainWindow::updateReservationStatus(int reservationId, const QString& newStatus)
{
    QJsonObject body;
    body["id"] = reservationId;
    body["status"] = newStatus;
    m_api->put("reservations", body, [this](bool ok, const QJsonValue&, const QString& msg) {
        showStatus(ok ? "Statut de réservation mis à jour." : msg, !ok);
        if (ok) loadReservations();
    });
}

void MainWindow::reserveClassAsMember(int sessionId)
{
    QJsonObject body;
    body["session_id"] = sessionId;
    m_api->post("reservations", body, [this](bool ok, const QJsonValue&, const QString& msg) {
        if (ok) {
            showStatus("Inscription confirmée !");
            loadAvailableClasses();
        } else {
            QMessageBox::warning(this, "Inscription impossible", msg);
        }
    });
}

void MainWindow::cancelReservationAsMember(int reservationId)
{
    if (QMessageBox::question(this, "Annuler", "Voulez-vous annuler cette réservation ?") != QMessageBox::Yes) {
        return;
    }
    QUrlQuery q;
    q.addQueryItem("id", QString::number(reservationId));
    m_api->del("reservations", q, [this](bool ok, const QJsonValue&, const QString& msg) {
        showStatus(ok ? "Réservation annulée." : msg, !ok);
        if (ok) refreshCurrentPage();
    });
}

void MainWindow::saveProfile()
{
    QJsonObject body;
    body["email"] = m_profEmail->text().trimmed();
    body["phone"] = m_profPhone->text().trimmed();
    if (m_profEmergency) {
        body["emergency_contact"] = m_profEmergency->text().trimmed();
    }
    m_api->put("profile", body, [this](bool ok, const QJsonValue& data, const QString& msg) {
        if (ok) {
            m_user = User::fromJson(data.toObject());
            showStatus("Profil mis à jour.");
        } else {
            showStatus(msg, true);
        }
    });
}

void MainWindow::changePassword()
{
    const QString oldP = m_profOldPass->text();
    const QString newP = m_profNewPass->text();
    const QString confP = m_profConfirmPass->text();

    if (newP.size() < 4) {
        QMessageBox::warning(this, "Mot de passe", "Le nouveau mot de passe doit contenir au moins 4 caractères.");
        return;
    }
    if (newP != confP) {
        QMessageBox::warning(this, "Mot de passe", "Les mots de passe ne correspondent pas.");
        return;
    }

    QJsonObject body;
    body["old_password"] = oldP;
    body["new_password"] = newP;
    m_api->post("auth/change-password", body, [this](bool ok, const QJsonValue&, const QString& msg) {
        if (ok) {
            m_profOldPass->clear();
            m_profNewPass->clear();
            m_profConfirmPass->clear();
            showStatus("Mot de passe modifié avec succès.");
        } else {
            QMessageBox::warning(this, "Erreur", msg);
        }
    });
}
