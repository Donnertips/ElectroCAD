/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QDialog>

class Diagram;
class QWidget;
class QListWidget;

namespace electrocad {

class CircuitAssignmentDocumentSession;

class CircuitAssignmentDialog final : public QDialog {
public:
    explicit CircuitAssignmentDialog(Diagram &diagram, QWidget *parent = nullptr);

    static void showForDiagram(Diagram *diagram, QWidget *parent = nullptr);

private:
    void reloadAssignments();
    void addAssignment();
    void editAssignment();
    void removeAssignment();

    Diagram *m_diagram = nullptr;
    CircuitAssignmentDocumentSession *m_session = nullptr;
    QListWidget *m_list = nullptr;
};

} // namespace electrocad
