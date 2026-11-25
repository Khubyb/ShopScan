#ifndef USERROLE_H
#define USERROLE_H

#include <QString>

enum class UserRole
{
    Cashier,
    Manager
};

class AuthManager
{
public:
    static UserRole currentRole()
    {
        return s_currentRole;
    }

    static void setRole(UserRole role)
    {
        s_currentRole = role;
    }

    static bool isManager()
    {
        return s_currentRole == UserRole::Manager;
    }

    static bool isCashier()
    {
        return s_currentRole == UserRole::Cashier;
    }

    static bool verifyManagerPasscode(const QString &passcode)
    {
        // Only "1234" is the valid manager passcode
        return passcode.trimmed() == QStringLiteral("1234");
    }

    static QString roleName(UserRole role)
    {
        return (role == UserRole::Manager) ? "Manager" : "Cashier";
    }

private:
    inline static UserRole s_currentRole = UserRole::Cashier;
};

#endif // USERROLE_H
