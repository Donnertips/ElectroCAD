/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignmentdocumentsession.h"

#include <QDialog>
#include <vector>

class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QListWidget;
class QPushButton;
class QCheckBox;
class QLabel;
class Diagram;

namespace electrocad {

class CircuitAssignmentDialog final : public QDialog {
public:
    CircuitAssignmentDialog(CircuitAssignmentDocumentSession &session,
                           Diagram &diagram,
                           QWidget *parent = nullptr);

private:
    struct TerminalChoice {
        TerminalRef reference;
        QString label;
    };

    void collectTerminals();
    void refreshAssignments();
    void loadSelectedAssignment();
    void clearForm();
    bool readForm(CircuitAssignment *assignment, QString *error) const;
    int terminalIndex(const TerminalRef &reference) const;
    void showError(const QString &message);

    CircuitAssignmentDocumentSession &m_session;
    Diagram &m_diagram;
    std::vector<TerminalChoice> m_terminal_choices;

    QListWidget *m_assignments = nullptr;
    QLabel *m_status = nullptr;
    QLineEdit *m_circuit_id = nullptr;
    QLineEdit *m_protection_id = nullptr;
    QLineEdit *m_load_id = nullptr;
    QLineEdit *m_load_description = nullptr;
    QComboBox *m_protection_terminal = nullptr;
    QComboBox *m_load_terminal = nullptr;
    QDoubleSpinBox *m_power = nullptr;
    QDoubleSpinBox *m_power_factor = nullptr;
    QDoubleSpinBox *m_efficiency = nullptr;
    QComboBox *m_supply = nullptr;
    QCheckBox *m_is_motor = nullptr;
    QDoubleSpinBox *m_starting_factor = nullptr;
    QLineEdit *m_cable_id = nullptr;
    QDoubleSpinBox *m_cable_length = nullptr;
    QDoubleSpinBox *m_cable_section = nullptr;
    QDoubleSpinBox *m_min_section = nullptr;
    QComboBox *m_installation_method = nullptr;
    QDoubleSpinBox *m_ambient_temperature = nullptr;
    QComboBox *m_grouped_circuits = nullptr;
    QDoubleSpinBox *m_protection_current = nullptr;
    QDoubleSpinBox *m_breaking_capacity = nullptr;
    QLineEdit *m_protection_curve = nullptr;
    QPushButton *m_add = nullptr;
    QPushButton *m_update = nullptr;
    QPushButton *m_remove = nullptr;
};

} // namespace electrocad
