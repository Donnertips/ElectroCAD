/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QDialog>

class Diagram;
class QWidget;
class QListWidget;
class QComboBox;
class QPushButton;
class QLabel;
class QCloseEvent;

namespace electrocad {

class CircuitAssignmentDocumentSession;

class CircuitAssignmentDialog final : public QDialog {
public:
    explicit CircuitAssignmentDialog(Diagram &diagram, QWidget *parent = nullptr);

    static void showForDiagram(Diagram *diagram, QWidget *parent = nullptr);

private:
    void reloadAssignments();
    void reloadTopology();
    void connectSelectedTerminals();
    void disconnectSelectedTerminals();
    void exportReport();
    void exportLabels();
    void addAssignment();
    void editAssignment();
    void removeAssignment();
    void refreshAssignmentPersistenceStatus();
    void retryAssignmentPersistence();
    void closeEvent(QCloseEvent *event) override;
    void reject() override;

    Diagram *m_diagram = nullptr;
    CircuitAssignmentDocumentSession *m_session = nullptr;
    QListWidget *m_list = nullptr;
    QComboBox *m_from_terminal = nullptr;
    QComboBox *m_to_terminal = nullptr;
    QListWidget *m_connections = nullptr;
    QPushButton *m_connect_button = nullptr;
    QPushButton *m_disconnect_button = nullptr;
    QLabel *m_topology_status = nullptr;
    QLabel *m_assignment_persistence_status = nullptr;
    QPushButton *m_retry_assignment_persistence = nullptr;
};

} // namespace electrocad
