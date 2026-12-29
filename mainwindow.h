#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QJsonArray>
#include <QJsonObject>
#include <QMainWindow>
#include <QMap>
#include <QVector>
#include <memory>

#include "declarations/ApiClient.h"
#include "declarations/User.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(ApiClient* api, std::unique_ptr<User> user, QWidget* parent = nullptr);
    ~MainWindow() override = default;

signals:
    void logoutRequested();

private:
    // Shell setup
    void buildUi();
    void addNavItem(const QString& key, const QString& label, QWidget* page);
    void switchPage(const QString& key);
    void refreshCurrentPage();
    void handleLogout();

    // Page builders
    QWidget* createStaffDashboardPage();
    QWidget* createMemberDashboardPage();
    QWidget* createEmployeesPage();
    QWidget* createMembersPage();
    QWidget* createMembershipsPage();
    QWidget* createSessionsPage();
    QWidget* createReservationsPage();
    QWidget* createPaymentsPage();
    QWidget* createMyMembershipPage();
    QWidget* createAvailableClassesPage();
    QWidget* createMyReservationsPage();
    QWidget* createProfilePage();

    // Loaders
    void loadDashboard();
    void loadEmployees();
    void loadMembers();
    void loadPlans();
    void loadMemberships();
    void loadSessions();
    void loadReservations();
    void loadPayments();
    void loadMyMembership();
    void loadAvailableClasses();
    void loadMyReservations();
    void preloadCoachesAndPlans();

    // Staff dialogs / actions
    void openEmployeeDialog(const QJsonObject& existing = {});
    void resetUserPasswordDialog(const QString& role, int userId, const QString& fullName);
    void openMemberDialog(const QJsonObject& existing = {});
    void openMemberHistoryDialog(int memberId, const QString& fullName);
    void openAssignMembershipDialog(int preselectedMemberId = 0);
    void updateMembershipStatus(int membershipId, const QString& newStatus);
    void openPlanDialog(const QJsonObject& existing = {});
    void openSessionDialog(const QJsonObject& existing = {});
    void openSessionRosterDialog(int sessionId, const QString& title);
    void openNewReservationDialog();
    void updateReservationStatus(int reservationId, const QString& newStatus);

    // Member actions
    void reserveClassAsMember(int sessionId);
    void cancelReservationAsMember(int reservationId);

    // Profile actions
    void saveProfile();
    void changePassword();

    // UI helpers
    QWidget* makePageHeader(const QString& title, const QString& subtitle,
                            QPushButton* extraBtn = nullptr);
    QWidget* makeStatCard(const QString& title, const QString& value,
                          const QString& accentColor, QLabel** outValueLabel);
    QTableWidget* makeTable(const QStringList& headers);
    void showStatus(const QString& msg, bool isError = false);
    bool isAdmin() const { return m_user && m_user->roleKey() == "admin"; }
    bool isStaff() const { return m_user && (m_user->roleKey() == "admin" || m_user->roleKey() == "employee"); }
    bool isMember() const { return m_user && m_user->roleKey() == "member"; }
    int selectedRowId(QTableWidget* table) const;

    ApiClient* m_api = nullptr;
    std::unique_ptr<User> m_user;

    // Navigation shell
    QStackedWidget* m_stack = nullptr;
    QMap<QString, int> m_pageIndex;
    QMap<QString, QPushButton*> m_navButtons;
    QString m_currentPage;

    // Cached lookup data
    QJsonArray m_cachedEmployees;
    QJsonArray m_cachedMembers;
    QJsonArray m_cachedPlans;
    QJsonArray m_cachedSessions;

    // Staff Dashboard widgets
    QLabel* m_dashCard1Val = nullptr;
    QLabel* m_dashCard2Val = nullptr;
    QLabel* m_dashCard3Val = nullptr;
    QLabel* m_dashCard4Val = nullptr;
    QLabel* m_dashCard5Val = nullptr;
    QLabel* m_dashLeftTitle = nullptr;
    QLabel* m_dashRightTitle = nullptr;
    QTableWidget* m_dashLeftTable = nullptr;
    QTableWidget* m_dashRightTable = nullptr;

    // Member Dashboard widgets
    QLabel* m_memHeroPlan = nullptr;
    QLabel* m_memHeroStatus = nullptr;
    QLabel* m_memHeroDates = nullptr;
    QLabel* m_memHeroDays = nullptr;
    QProgressBar* m_memHeroProgress = nullptr;
    QLabel* m_memUpcomingVal = nullptr;
    QLabel* m_memAttendedVal = nullptr;
    QTableWidget* m_memDashTable = nullptr;

    // Employees page
    QLineEdit* m_empSearch = nullptr;
    QTableWidget* m_empTable = nullptr;

    // Members page
    QLineEdit* m_memSearch = nullptr;
    QTableWidget* m_memTable = nullptr;

    // Memberships & Plans page
    QComboBox* m_msStatusFilter = nullptr;
    QTableWidget* m_msTable = nullptr;
    QTableWidget* m_planTable = nullptr;

    // Sessions page
    QLineEdit* m_sessSearch = nullptr;
    QComboBox* m_sessTypeFilter = nullptr;
    QTableWidget* m_sessTable = nullptr;

    // Reservations page
    QComboBox* m_resStatusFilter = nullptr;
    QTableWidget* m_resTable = nullptr;

    // Payments page
    QComboBox* m_payMethodFilter = nullptr;
    QLabel* m_payTotalLabel = nullptr;
    QTableWidget* m_payTable = nullptr;

    // Member: My Membership page
    QLabel* m_myMsPlan = nullptr;
    QLabel* m_myMsStatus = nullptr;
    QLabel* m_myMsRange = nullptr;
    QLabel* m_myMsDays = nullptr;
    QProgressBar* m_myMsProgress = nullptr;
    QTableWidget* m_myMsHistoryTable = nullptr;
    QTableWidget* m_myPayHistoryTable = nullptr;

    // Member: Available classes
    QLineEdit* m_clsSearch = nullptr;
    QComboBox* m_clsTypeFilter = nullptr;
    QTableWidget* m_clsTable = nullptr;

    // Member: My Reservations
    QTableWidget* m_myResTable = nullptr;

    // Profile page
    QLineEdit* m_profEmail = nullptr;
    QLineEdit* m_profPhone = nullptr;
    QLineEdit* m_profEmergency = nullptr;
    QLineEdit* m_profOldPass = nullptr;
    QLineEdit* m_profNewPass = nullptr;
    QLineEdit* m_profConfirmPass = nullptr;
};

#endif // MAINWINDOW_H
