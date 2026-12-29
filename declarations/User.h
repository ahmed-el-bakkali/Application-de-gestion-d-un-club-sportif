#pragma once

#include <QJsonObject>
#include <QString>
#include <memory>

class User {
public:
    User(int id, QString username, QString email, QString firstName, QString lastName, QString phone);
    virtual ~User() = default;

    int id() const { return m_id; }
    QString username() const { return m_username; }
    QString email() const { return m_email; }
    QString firstName() const { return m_firstName; }
    QString lastName() const { return m_lastName; }
    QString fullName() const { return (m_firstName + " " + m_lastName).trimmed(); }
    QString phone() const { return m_phone; }

    void setEmail(const QString& email) { m_email = email; }
    void setPhone(const QString& phone) { m_phone = phone; }

    virtual QString roleKey() const = 0;
    virtual QString roleLabel() const = 0;
    virtual QString badgeColor() const = 0;

    static std::unique_ptr<User> fromJson(const QJsonObject& obj);

private:
    int m_id;
    QString m_username;
    QString m_email;
    QString m_firstName;
    QString m_lastName;
    QString m_phone;
};

class Admin : public User {
public:
    using User::User;
    QString roleKey() const override { return "admin"; }
    QString roleLabel() const override { return "ADMIN"; }
    QString badgeColor() const override { return "#f59e0b"; }
};

class Employee : public User {
public:
    Employee(int id, QString username, QString email, QString firstName, QString lastName,
             QString phone, QString position, QString hireDate, double salary);

    QString roleKey() const override { return "employee"; }
    QString roleLabel() const override { return "EMPLOYÉ"; }
    QString badgeColor() const override { return "#3b82f6"; }

    QString position() const { return m_position; }
    QString hireDate() const { return m_hireDate; }
    double salary() const { return m_salary; }

private:
    QString m_position;
    QString m_hireDate;
    double m_salary;
};

class Member : public User {
public:
    Member(int id, QString username, QString email, QString firstName, QString lastName,
           QString phone, int age, QString registrationDate, QString emergencyContact);

    QString roleKey() const override { return "member"; }
    QString roleLabel() const override { return "MEMBRE"; }
    QString badgeColor() const override { return "#10b981"; }

    int age() const { return m_age; }
    QString registrationDate() const { return m_registrationDate; }
    QString emergencyContact() const { return m_emergencyContact; }
    void setEmergencyContact(const QString& contact) { m_emergencyContact = contact; }

private:
    int m_age;
    QString m_registrationDate;
    QString m_emergencyContact;
};
