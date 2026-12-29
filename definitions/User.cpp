#include "declarations/User.h"

User::User(int id, QString username, QString email, QString firstName, QString lastName, QString phone)
    : m_id(id)
    , m_username(std::move(username))
    , m_email(std::move(email))
    , m_firstName(std::move(firstName))
    , m_lastName(std::move(lastName))
    , m_phone(std::move(phone))
{
}

Employee::Employee(int id, QString username, QString email, QString firstName, QString lastName,
                   QString phone, QString position, QString hireDate, double salary)
    : User(id, std::move(username), std::move(email), std::move(firstName), std::move(lastName), std::move(phone))
    , m_position(std::move(position))
    , m_hireDate(std::move(hireDate))
    , m_salary(salary)
{
}

Member::Member(int id, QString username, QString email, QString firstName, QString lastName,
               QString phone, int age, QString registrationDate, QString emergencyContact)
    : User(id, std::move(username), std::move(email), std::move(firstName), std::move(lastName), std::move(phone))
    , m_age(age)
    , m_registrationDate(std::move(registrationDate))
    , m_emergencyContact(std::move(emergencyContact))
{
}

std::unique_ptr<User> User::fromJson(const QJsonObject& obj)
{
    const int id = obj.value("id").toInt();
    const QString username = obj.value("username").toString();
    const QString email = obj.value("email").toString();
    const QString firstName = obj.value("first_name").toString();
    const QString lastName = obj.value("last_name").toString();
    const QString phone = obj.value("phone").toString();
    const QString role = obj.value("role").toString();

    if (role == "admin") {
        return std::make_unique<Admin>(id, username, email, firstName, lastName, phone);
    }
    if (role == "employee") {
        const QJsonObject emp = obj.value("employee").toObject();
        return std::make_unique<Employee>(
            id, username, email, firstName, lastName, phone,
            emp.value("position").toString("Employé"),
            emp.value("hire_date").toString(),
            emp.value("salary").toString().toDouble() > 0.0
                ? emp.value("salary").toString().toDouble()
                : emp.value("salary").toDouble()
        );
    }
    const QJsonObject mem = obj.value("member").toObject();
    return std::make_unique<Member>(
        id, username, email, firstName, lastName, phone,
        mem.value("age").toInt(),
        mem.value("registration_date").toString(),
        mem.value("emergency_contact").toString()
    );
}
