/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentdialog.h"

#include "diagram.h"
#include "qetgraphicsitem/element.h"
#include "qetgraphicsitem/terminal.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>

namespace electrocad {
namespace {

QDoubleSpinBox *makeNumber(QWidget *parent, double minimum, double maximum,
                           int decimals, double value, const QString &suffix = {})
{
    auto *spin = new QDoubleSpinBox(parent);
    spin->setRange(minimum, maximum);
    spin->setDecimals(decimals);
    spin->setValue(value);
    spin->setSuffix(suffix);
    return spin;
}

QString shortUuid(const QString &uuid)
{
    return uuid.left(8);
}

} // namespace

CircuitAssignmentDialog::CircuitAssignmentDialog(
    CircuitAssignmentDocumentSession &session, Diagram &diagram, QWidget *parent)
    : QDialog(parent), m_session(session), m_diagram(diagram)
{
    setWindowTitle(tr("Gestão de circuitos"));
    resize(920, 680);

    auto *root = new QVBoxLayout(this);
    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    root->addWidget(m_status);

    auto *content = new QHBoxLayout;
    root->addLayout(content, 1);

    auto *left = new QVBoxLayout;
    content->addLayout(left, 1);
    left->addWidget(new QLabel(tr("Circuitos atribuídos à folha"), this));
    m_assignments = new QListWidget(this);
    left->addWidget(m_assignments, 1);

    auto *formBox = new QGroupBox(tr("Dados do circuito"), this);
    auto *form = new QFormLayout(formBox);
    content->addWidget(formBox, 2);

    m_circuit_id = new QLineEdit(formBox);
    m_protection_id = new QLineEdit(formBox);
    m_load_id = new QLineEdit(formBox);
    m_load_description = new QLineEdit(formBox);
    m_protection_terminal = new QComboBox(formBox);
    m_load_terminal = new QComboBox(formBox);
    m_power = makeNumber(formBox, 0.001, 100000000.0, 2, 1000.0, tr(" W"));
    m_power_factor = makeNumber(formBox, 0.01, 1.0, 3, 0.9);
    m_efficiency = makeNumber(formBox, 0.01, 1.0, 3, 0.9);
    m_supply = new QComboBox(formBox);
    m_supply->addItem(tr("Monofásica — 230 V"), static_cast<int>(SupplySystem::SinglePhase230));
    m_supply->addItem(tr("Trifásica — 400 V"), static_cast<int>(SupplySystem::ThreePhase400));
    m_is_motor = new QCheckBox(tr("Carga motorizada"), formBox);
    m_starting_factor = makeNumber(formBox, 1.0, 30.0, 2, 1.0);
    m_cable_id = new QLineEdit(formBox);
    m_cable_length = makeNumber(formBox, 0.001, 100000.0, 2, 10.0, tr(" m"));
    m_cable_section = makeNumber(formBox, 0.0, 1000.0, 2, 2.5, tr(" mm²"));
    m_min_section = makeNumber(formBox, 0.1, 1000.0, 2, 2.5, tr(" mm²"));
    m_installation_method = new QComboBox(formBox);
    m_installation_method->addItem(QStringLiteral("B1"), static_cast<int>(InstallationMethod::B1));
    m_installation_method->addItem(QStringLiteral("B2"), static_cast<int>(InstallationMethod::B2));
    m_installation_method->addItem(QStringLiteral("C"), static_cast<int>(InstallationMethod::C));
    m_ambient_temperature = makeNumber(formBox, -40.0, 100.0, 1, 30.0, tr(" °C"));
    m_grouped_circuits = new QComboBox(formBox);
    for (int count = 1; count <= 6; ++count) {
        m_grouped_circuits->addItem(QString::number(count), count);
    }
    m_protection_current = makeNumber(formBox, 0.01, 10000.0, 2, 10.0, tr(" A"));
    m_breaking_capacity = makeNumber(formBox, 0.0, 10000.0, 2, 0.0, tr(" kA"));
    m_protection_curve = new QLineEdit(formBox);

    form->addRow(tr("Identificação do circuito"), m_circuit_id);
    form->addRow(tr("Referência da proteção"), m_protection_id);
    form->addRow(tr("Terminal da proteção"), m_protection_terminal);
    form->addRow(tr("Referência da carga"), m_load_id);
    form->addRow(tr("Descrição da carga"), m_load_description);
    form->addRow(tr("Terminal da carga"), m_load_terminal);
    form->addRow(tr("Potência"), m_power);
    form->addRow(tr("Fator de potência"), m_power_factor);
    form->addRow(tr("Rendimento"), m_efficiency);
    form->addRow(tr("Alimentação"), m_supply);
    form->addRow(QString(), m_is_motor);
    form->addRow(tr("Fator de arranque"), m_starting_factor);
    form->addRow(tr("Identificação do cabo"), m_cable_id);
    form->addRow(tr("Comprimento"), m_cable_length);
    form->addRow(tr("Secção instalada"), m_cable_section);
    form->addRow(tr("Secção mínima"), m_min_section);
    form->addRow(tr("Método de instalação"), m_installation_method);
    form->addRow(tr("Temperatura ambiente"), m_ambient_temperature);
    form->addRow(tr("Circuitos agrupados"), m_grouped_circuits);
    form->addRow(tr("Corrente nominal da proteção"), m_protection_current);
    form->addRow(tr("Poder de corte"), m_breaking_capacity);
    form->addRow(tr("Curva da proteção"), m_protection_curve);

    auto *buttons = new QHBoxLayout;
    root->addLayout(buttons);
    m_add = new QPushButton(tr("Adicionar"), this);
    m_update = new QPushButton(tr("Guardar alterações"), this);
    m_remove = new QPushButton(tr("Remover"), this);
    auto *close = new QPushButton(tr("Fechar"), this);
    buttons->addWidget(m_add);
    buttons->addWidget(m_update);
    buttons->addWidget(m_remove);
    buttons->addStretch(1);
    buttons->addWidget(close);

    connect(m_assignments, &QListWidget::currentRowChanged,
            this, [this](int) { loadSelectedAssignment(); });
    connect(m_add, &QPushButton::clicked, this, [this]() {
        CircuitAssignment assignment;
        QString error;
        if (!readForm(&assignment, &error)) {
            showError(error);
            return;
        }
        auto *bridge = m_session.commandBridge();
        if (!bridge || !bridge->add(assignment, &error)) {
            showError(error.isEmpty() ? m_session.persistenceError() : error);
            return;
        }
        refreshAssignments();
        clearForm();
    });
    connect(m_update, &QPushButton::clicked, this, [this]() {
        const auto *selected = m_assignments->currentItem();
        if (!selected) {
            return;
        }
        CircuitAssignment assignment;
        QString error;
        if (!readForm(&assignment, &error)) {
            showError(error);
            return;
        }
        assignment.circuit_id = selected->data(Qt::UserRole).toString();
        auto *bridge = m_session.commandBridge();
        if (!bridge || !bridge->update(assignment, &error)) {
            showError(error.isEmpty() ? m_session.persistenceError() : error);
            return;
        }
        refreshAssignments();
    });
    connect(m_remove, &QPushButton::clicked, this, [this]() {
        const auto *selected = m_assignments->currentItem();
        if (!selected) {
            return;
        }
        const QString id = selected->data(Qt::UserRole).toString();
        if (QMessageBox::question(this, tr("Remover circuito"),
                                  tr("Pretende remover o circuito %1?").arg(id))
            != QMessageBox::Yes) {
            return;
        }
        QString error;
        auto *bridge = m_session.commandBridge();
        if (!bridge || !bridge->remove(id, &error)) {
            showError(error.isEmpty() ? m_session.persistenceError() : error);
            return;
        }
        refreshAssignments();
        clearForm();
    });
    connect(close, &QPushButton::clicked, this, &QDialog::accept);

    m_session.topology().refreshNow();
    collectTerminals();
    refreshAssignments();

    if (!m_session.assignmentsLoaded() || !m_session.commandBridge()) {
        m_status->setText(m_session.persistenceError().isEmpty()
            ? tr("A edição de circuitos está indisponível para esta folha.")
            : m_session.persistenceError());
        m_add->setEnabled(false);
        m_update->setEnabled(false);
        m_remove->setEnabled(false);
    } else if (m_terminal_choices.size() < 2) {
        m_status->setText(tr("Coloque pelo menos dois terminais no esquema e ligue-os antes de atribuir um circuito."));
        m_add->setEnabled(false);
        m_update->setEnabled(false);
    } else {
        m_status->setText(tr("As atribuições são guardadas no projeto e utilizam o histórico Undo/Redo nativo."));
    }
}

void CircuitAssignmentDialog::collectTerminals()
{
    m_terminal_choices.clear();
    m_protection_terminal->clear();
    m_load_terminal->clear();

    for (Element *element : m_diagram.elements()) {
        if (!element) {
            continue;
        }
        QString componentLabel = element->actualLabel().trimmed();
        if (componentLabel.isEmpty()) {
            componentLabel = element->name();
        }
        const QString componentUuid = element->uuid().toString(QUuid::WithoutBraces);
        for (Terminal *terminal : element->terminals()) {
            if (!terminal) {
                continue;
            }
            const QString terminalUuid = terminal->stableUuid().toString(QUuid::WithoutBraces);
            TerminalChoice choice;
            choice.reference = {componentUuid.toStdString(), terminalUuid.toStdString()};
            choice.label = QStringLiteral("%1 / %2  [%3]")
                .arg(componentLabel, terminal->name(), shortUuid(terminalUuid));
            m_terminal_choices.push_back(choice);
        }
    }

    for (std::size_t index = 0; index < m_terminal_choices.size(); ++index) {
        const QString label = m_terminal_choices[index].label;
        m_protection_terminal->addItem(label, static_cast<int>(index));
        m_load_terminal->addItem(label, static_cast<int>(index));
    }
}

int CircuitAssignmentDialog::terminalIndex(const TerminalRef &reference) const
{
    for (std::size_t index = 0; index < m_terminal_choices.size(); ++index) {
        if (m_terminal_choices[index].reference == reference) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

void CircuitAssignmentDialog::refreshAssignments()
{
    const QSignalBlocker blocker(m_assignments);
    m_assignments->clear();
    const auto &assignments = m_session.editor().assignments();
    for (const CircuitAssignment &assignment : assignments) {
        auto *item = new QListWidgetItem(
            QStringLiteral("%1 — %2 (%3 W)")
                .arg(assignment.circuit_id, assignment.load_id)
                .arg(assignment.load.power_w, 0, 'f', 0),
            m_assignments);
        item->setData(Qt::UserRole, assignment.circuit_id);
    }
    m_update->setEnabled(!assignments.isEmpty() && m_session.commandBridge());
    m_remove->setEnabled(!assignments.isEmpty() && m_session.commandBridge());
}

void CircuitAssignmentDialog::loadSelectedAssignment()
{
    const auto *item = m_assignments->currentItem();
    if (!item) {
        m_update->setEnabled(false);
        m_remove->setEnabled(false);
        return;
    }
    const CircuitAssignment *assignment =
        m_session.editor().find(item->data(Qt::UserRole).toString());
    if (!assignment) {
        return;
    }

    m_circuit_id->setText(assignment->circuit_id);
    m_circuit_id->setReadOnly(true);
    m_protection_id->setText(assignment->protection_id);
    m_load_id->setText(assignment->load_id);
    m_load_description->setText(assignment->load_description);
    m_protection_terminal->setCurrentIndex(terminalIndex(assignment->protection_terminal));
    m_load_terminal->setCurrentIndex(terminalIndex(assignment->load_terminal));
    m_power->setValue(assignment->load.power_w);
    m_power_factor->setValue(assignment->load.power_factor);
    m_efficiency->setValue(assignment->load.efficiency);
    m_supply->setCurrentIndex(m_supply->findData(static_cast<int>(assignment->load.supply)));
    m_is_motor->setChecked(assignment->load.is_motor);
    m_starting_factor->setValue(assignment->load.starting_factor);
    m_cable_id->setText(assignment->cable.id);
    m_cable_length->setValue(assignment->cable.length_m);
    m_cable_section->setValue(assignment->cable.cross_section_mm2);
    m_min_section->setValue(assignment->cable.min_cross_section_mm2);
    m_installation_method->setCurrentIndex(
        m_installation_method->findData(static_cast<int>(assignment->cable.method)));
    m_ambient_temperature->setValue(assignment->cable.ambient_temperature_c);
    m_grouped_circuits->setCurrentIndex(m_grouped_circuits->findData(assignment->cable.grouped_circuits));
    m_protection_current->setValue(assignment->protection.rated_current_a);
    m_breaking_capacity->setValue(assignment->protection.breaking_capacity_ka);
    m_protection_curve->setText(assignment->protection.curve);
    m_update->setEnabled(true);
    m_remove->setEnabled(true);
}

void CircuitAssignmentDialog::clearForm()
{
    m_assignments->clearSelection();
    m_assignments->setCurrentRow(-1);
    m_circuit_id->clear();
    m_circuit_id->setReadOnly(false);
    m_protection_id->clear();
    m_load_id->clear();
    m_load_description->clear();
    if (m_protection_terminal->count() > 0) m_protection_terminal->setCurrentIndex(0);
    if (m_load_terminal->count() > 1) m_load_terminal->setCurrentIndex(1);
    m_power->setValue(1000.0);
    m_power_factor->setValue(0.9);
    m_efficiency->setValue(0.9);
    m_supply->setCurrentIndex(0);
    m_is_motor->setChecked(false);
    m_starting_factor->setValue(1.0);
    m_cable_id->clear();
    m_cable_length->setValue(10.0);
    m_cable_section->setValue(2.5);
    m_min_section->setValue(2.5);
    m_installation_method->setCurrentIndex(0);
    m_ambient_temperature->setValue(30.0);
    m_grouped_circuits->setCurrentIndex(0);
    m_protection_current->setValue(10.0);
    m_breaking_capacity->setValue(0.0);
    m_protection_curve->clear();
    m_update->setEnabled(false);
    m_remove->setEnabled(false);
}

bool CircuitAssignmentDialog::readForm(CircuitAssignment *assignment, QString *error) const
{
    if (!assignment) {
        if (error) *error = tr("Não foi possível ler os dados do formulário.");
        return false;
    }
    if (m_circuit_id->text().trimmed().isEmpty()) {
        if (error) *error = tr("Indique a identificação do circuito.");
        return false;
    }
    if (m_protection_terminal->currentIndex() < 0 || m_load_terminal->currentIndex() < 0) {
        if (error) *error = tr("Selecione os terminais da proteção e da carga.");
        return false;
    }
    const int protectionIndex = m_protection_terminal->currentData().toInt();
    const int loadIndex = m_load_terminal->currentData().toInt();
    if (protectionIndex < 0 || loadIndex < 0
        || static_cast<std::size_t>(protectionIndex) >= m_terminal_choices.size()
        || static_cast<std::size_t>(loadIndex) >= m_terminal_choices.size()) {
        if (error) *error = tr("A seleção de terminais já não é válida.");
        return false;
    }

    assignment->circuit_id = m_circuit_id->text().trimmed();
    assignment->protection_id = m_protection_id->text().trimmed();
    assignment->protection_terminal = m_terminal_choices[protectionIndex].reference;
    assignment->load_id = m_load_id->text().trimmed();
    assignment->load_description = m_load_description->text().trimmed();
    assignment->load_terminal = m_terminal_choices[loadIndex].reference;
    assignment->load.id = assignment->load_id;
    assignment->load.description = assignment->load_description;
    assignment->load.power_w = m_power->value();
    assignment->load.power_factor = m_power_factor->value();
    assignment->load.efficiency = m_efficiency->value();
    assignment->load.supply = static_cast<SupplySystem>(m_supply->currentData().toInt());
    assignment->load.is_motor = m_is_motor->isChecked();
    assignment->load.starting_factor = m_starting_factor->value();
    assignment->cable.id = m_cable_id->text().trimmed();
    assignment->cable.from_id = assignment->protection_id;
    assignment->cable.to_id = assignment->load_id;
    assignment->cable.length_m = m_cable_length->value();
    assignment->cable.cross_section_mm2 = m_cable_section->value();
    assignment->cable.min_cross_section_mm2 = m_min_section->value();
    assignment->cable.method = static_cast<InstallationMethod>(m_installation_method->currentData().toInt());
    assignment->cable.ambient_temperature_c = m_ambient_temperature->value();
    assignment->cable.grouped_circuits = m_grouped_circuits->currentData().toInt();
    assignment->protection.id = assignment->protection_id;
    assignment->protection.description = assignment->protection_id;
    assignment->protection.rated_current_a = m_protection_current->value();
    assignment->protection.breaking_capacity_ka = m_breaking_capacity->value();
    assignment->protection.curve = m_protection_curve->text().trimmed();
    return true;
}

void CircuitAssignmentDialog::showError(const QString &message)
{
    QMessageBox::warning(this, tr("Gestão de circuitos"),
                         message.isEmpty() ? tr("A operação não pôde ser concluída.") : message);
}

} // namespace electrocad
