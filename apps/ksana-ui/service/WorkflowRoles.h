#ifndef KSANA_UI_WORKFLOW_ROLES_H
#define KSANA_UI_WORKFLOW_ROLES_H

#include <QString>

namespace ksana::ui {

[[nodiscard]] bool fileNameMatchesWorkflowRole(const QString& fileName, const QString& role);
[[nodiscard]] bool databaseMatchesWorkflowRole(
    const QString& storageName, const QString& fileName, const QString& role);

} // namespace ksana::ui

#endif // KSANA_UI_WORKFLOW_ROLES_H
