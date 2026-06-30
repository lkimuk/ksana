#include "service/WorkflowRoles.h"

namespace ksana::ui {
namespace {

QString normalized_role(const QString& role)
{
    return role.trimmed().toLower();
}

bool contains_role_text(const QString& value, const QString& role)
{
    return value.contains(role, Qt::CaseInsensitive);
}

} // namespace

bool fileNameMatchesWorkflowRole(const QString& fileName, const QString& role)
{
    const auto normalizedRole = normalized_role(role);
    if (normalizedRole.isEmpty()) {
        return false;
    }

    const auto normalizedFileName = fileName.toLower();
    if (normalizedRole == QStringLiteral("message")) {
        return (normalizedFileName.contains(QStringLiteral("message"))
                   || normalizedFileName.contains(QStringLiteral("msg")))
            && !normalizedFileName.contains(QStringLiteral("resource"))
            && !normalizedFileName.contains(QStringLiteral("fts"));
    }
    if (normalizedRole == QStringLiteral("message-resource")) {
        return normalizedFileName.contains(QStringLiteral("message_resource"))
            || normalizedFileName.contains(QStringLiteral("messageresource"))
            || normalizedFileName.contains(QStringLiteral("resource"));
    }
    if (normalizedRole == QStringLiteral("contacts")) {
        return normalizedFileName.contains(QStringLiteral("contact"));
    }
    if (normalizedRole == QStringLiteral("head-images")) {
        return normalizedFileName.contains(QStringLiteral("head"))
            || normalizedFileName.contains(QStringLiteral("avatar"));
    }
    if (normalizedRole == QStringLiteral("moments")) {
        return normalizedFileName.contains(QStringLiteral("sns"));
    }
    return normalizedFileName.contains(normalizedRole);
}

bool databaseMatchesWorkflowRole(
    const QString& storageName, const QString& fileName, const QString& role)
{
    const auto normalizedRole = normalized_role(role);
    if (normalizedRole.isEmpty()) {
        return false;
    }

    const auto normalizedStorage = storageName.toLower();
    if (normalizedRole == QStringLiteral("message")) {
        return normalizedStorage == QStringLiteral("message")
            && fileNameMatchesWorkflowRole(fileName, normalizedRole);
    }
    if (normalizedRole == QStringLiteral("message-resource")) {
        return normalizedStorage == QStringLiteral("message")
            && fileNameMatchesWorkflowRole(fileName, normalizedRole);
    }
    if (normalizedRole == QStringLiteral("contacts")) {
        return normalizedStorage == QStringLiteral("contact")
            || fileNameMatchesWorkflowRole(fileName, normalizedRole);
    }
    if (normalizedRole == QStringLiteral("head-images")
        || normalizedRole == QStringLiteral("moments")) {
        return (normalizedRole == QStringLiteral("moments")
                   && normalizedStorage == QStringLiteral("sns"))
            || fileNameMatchesWorkflowRole(fileName, normalizedRole);
    }
    return contains_role_text(fileName, normalizedRole)
        || contains_role_text(storageName, normalizedRole);
}

} // namespace ksana::ui
