/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentdialog.h"

#include "circuitassignmentdocumentsession.h"
#include "designreport.h"
#include "labelexport.h"
#include "diagram.h"
#include "identificationpersistence.h"
#include "qetproject.h"
#include "qetgraphicsitem/element.h"
#include "qetgraphicsitem/terminal.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QFrame>
#include <QComboBox>
#include <QUndoStack>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QStringList>
#include <QUuid>
#include <QSaveFile>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QVariantMap>

#include <algorithm>
#include <string>

namespace electrocad {
namespace {

QString terminalLabel(const TerminalRef &terminal)
{
    return QString::fromStdString(terminal.component_id)
        + QStringLiteral(" / ")
        + QString::fromStdString(terminal.terminal_id);
}

QVariantMap terminalData(const TerminalRef &terminal)
{
    return {{QStringLiteral("component"), QString::fromStdString(terminal.component_id)},
            {QStringLiteral("terminal"), QString::fromStdString(terminal.terminal_id)}};
}

TerminalRef terminalFromMap(const QVariantMap &data)
{
    return {data.value(QStringLiteral("component")).toString().toStdString(),
            data.value(QStringLiteral("terminal")).toString().toStdString()};
}

TerminalRef terminalFromCombo(const QComboBox *combo)
{
    return terminalFromMap(combo->currentData().toMap());
}

QVariantMap connectionData(const Connection &connection)
{
    return {{QStringLiteral("fromComponent"), QString::fromStdString(connection.from.component_id)},
            {QStringLiteral("fromTerminal"), QString::fromStdString(connection.from.terminal_id)},
            {QStringLiteral("toComponent"), QString::fromStdString(connection.to.component_id)},
            {QStringLiteral("toTerminal"), QString::fromStdString(connection.to.terminal_id)}};
}

void populateTerminals(QComboBox *combo, const ElectricalModel &model,
                       const TerminalRef &selected)
{
    combo->clear();
    int selectedIndex = -1;
    for (const TerminalRef &terminal : model.terminals()) {
        combo->addItem(terminalLabel(terminal), terminalData(terminal));
        if (terminal == selected) {
            selectedIndex = combo->count() - 1;
        }
    }
    if (selectedIndex >= 0) {
        combo->setCurrentIndex(selectedIndex);
    }
}

/**
 * Return the native QET designation for a selected terminal only when it
 * resolves to exactly one placed element and that designation is unique in
 * the project. This keeps ElectroCAD assignments aligned with QET's own
 * IEC-style numbering without guessing from opaque UUIDs.
 */
QString uniqueDeviceLabelForTerminal(Diagram *diagram, const TerminalRef &reference)
{
    if (!diagram || reference.component_id.empty() || reference.terminal_id.empty()) {
        return {};
    }

    Element *owner = nullptr;
    for (Element *element : diagram->elements()) {
        if (!element || element->uuid().toString(QUuid::WithoutBraces)
                != QString::fromStdString(reference.component_id)) {
            continue;
        }
        for (Terminal *terminal : element->terminals()) {
            if (terminal && terminal->stableUuid().toString(QUuid::WithoutBraces)
                    == QString::fromStdString(reference.terminal_id)) {
                if (owner) return {};
                owner = element;
                break;
            }
        }
    }
    if (!owner) return {};

    const QString label = owner->actualLabel().trimmed();
    if (label.isEmpty()) return {};

    int matches = 0;
    for (Element *element : diagram->elements()) {
        if (element && element->actualLabel().trimmed() == label) {
            ++matches;
            if (matches > 1) return {};
        }
    }
    return label;
}

class IdentifierConfigurationDialog final : public QDialog
{
public:
    IdentifierConfigurationDialog(const IdentificationService &service, QWidget *parent)
        : QDialog(parent)
    {
        setWindowTitle(tr("Configuração dos identificadores"));
        setMinimumWidth(420);
        auto *layout = new QVBoxLayout(this);
        auto *form = new QFormLayout;
        layout->addWidget(new QLabel(
            tr("Escolha a numeração predefinida ou personalize os prefixos. "
               "A alteração só afeta os novos identificadores."), this));
        m_mode = new QComboBox(this);
        m_mode->addItem(tr("Predefinido"), QStringLiteral("default"));
        m_mode->addItem(tr("Personalizado"), QStringLiteral("custom"));
        form->addRow(tr("Modo"), m_mode);
        const QString circuit = service.prefix(QStringLiteral("circuit"));
        const QString protection = service.prefix(QStringLiteral("protection"));
        const QString load = service.prefix(QStringLiteral("load"));
        m_circuit = makePrefixEdit(circuit);
        m_protection = makePrefixEdit(protection);
        m_load = makePrefixEdit(load);
        m_initialNumber = new QSpinBox(this);
        m_initialNumber->setRange(1, 999999999);
        const int highestCounter = qMax(service.count(QStringLiteral("circuit")),
            qMax(service.count(QStringLiteral("protection")), service.count(QStringLiteral("load"))));
        m_initialNumber->setValue(highestCounter >= 999999999 ? 999999999 : highestCounter + 1);
        form->addRow(tr("Circuitos"), m_circuit);
        form->addRow(tr("Proteções"), m_protection);
        form->addRow(tr("Motores / cargas"), m_load);
        form->addRow(tr("Número inicial"), m_initialNumber);
        layout->addLayout(form);
        const bool isDefault = circuit == QStringLiteral("C")
            && protection == QStringLiteral("Q") && load == QStringLiteral("M");
        m_mode->setCurrentIndex(isDefault ? 0 : 1);
        updateCustomFields();
        connect(m_mode, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this] { updateCustomFields(); });
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel,
                                             this);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            if (m_mode->currentData().toString() == QStringLiteral("default")) {
                accept();
                return;
            }
            const QStringList values{m_circuit->text().trimmed(),
                                     m_protection->text().trimmed(),
                                     m_load->text().trimmed()};
            const QRegularExpression valid(QStringLiteral("^[A-Za-z][A-Za-z0-9_-]{0,11}$"));
            for (const QString &value : values) {
                if (!valid.match(value).hasMatch()) {
                    QMessageBox::warning(this, tr("Prefixo inválido"),
                        tr("Cada prefixo deve começar por uma letra e conter até 12 "
                           "letras, números, hífenes ou underscores."));
                    return;
                }
            }
            if (values[0].compare(values[1], Qt::CaseInsensitive) == 0
                || values[0].compare(values[2], Qt::CaseInsensitive) == 0
                || values[1].compare(values[2], Qt::CaseInsensitive) == 0) {
                QMessageBox::warning(this, tr("Prefixos repetidos"),
                    tr("Os três prefixos têm de ser diferentes."));
                return;
            }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }

    bool isDefault() const
    {
        return m_mode->currentData().toString() == QStringLiteral("default");
    }

    QString circuitPrefix() const { return isDefault() ? QStringLiteral("C") : m_circuit->text().trimmed(); }
    QString protectionPrefix() const { return isDefault() ? QStringLiteral("Q") : m_protection->text().trimmed(); }
    QString loadPrefix() const { return isDefault() ? QStringLiteral("M") : m_load->text().trimmed(); }
    int initialNumber() const { return m_initialNumber->value(); }

private:
    static QLineEdit *makePrefixEdit(const QString &value)
    {
        auto *edit = new QLineEdit(value);
        edit->setMaxLength(12);
        edit->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("^[A-Za-z][A-Za-z0-9_-]{0,11}$")), edit));
        return edit;
    }

    void updateCustomFields()
    {
        const bool enabled = !isDefault();
        m_circuit->setEnabled(enabled);
        m_protection->setEnabled(enabled);
        m_load->setEnabled(enabled);
        m_initialNumber->setEnabled(enabled);
    }

    QComboBox *m_mode = nullptr;
    QLineEdit *m_circuit = nullptr;
    QLineEdit *m_protection = nullptr;
    QLineEdit *m_load = nullptr;
    QSpinBox *m_initialNumber = nullptr;
};

class CircuitAssignmentForm final : public QDialog
{
public:
    CircuitAssignmentForm(const ElectricalModel &model,
                          const CircuitAssignment *existing,
                          QWidget *parent,
                          Diagram *diagram = nullptr,
                          const QString &suggestedCircuitId = {},
                          const QString &suggestedProtectionId = {},
                          const QString &suggestedLoadId = {})
        : QDialog(parent), m_diagram(diagram),
          m_suggestedProtectionId(suggestedProtectionId),
          m_suggestedLoadId(suggestedLoadId)
    {
        setWindowTitle(existing ? tr("Editar circuito") : tr("Adicionar circuito"));
        setMinimumWidth(520);

        auto *layout = new QVBoxLayout(this);
        auto *form = new QFormLayout;
        layout->addLayout(form);

        m_circuitId = new QLineEdit;
        m_protectionId = new QLineEdit;
        m_loadId = new QLineEdit;
        m_description = new QLineEdit;
        m_protectionTerminal = new QComboBox;
        m_loadTerminal = new QComboBox;
        populateTerminals(m_protectionTerminal, model,
                          existing ? existing->protection_terminal : TerminalRef{});
        populateTerminals(m_loadTerminal, model,
                          existing ? existing->load_terminal : TerminalRef{});

        form->addRow(tr("Identificação do circuito"), m_circuitId);
        form->addRow(tr("Identificação da proteção"), m_protectionId);
        form->addRow(tr("Terminal da proteção"), m_protectionTerminal);
        form->addRow(tr("Identificação da carga"), m_loadId);
        form->addRow(tr("Descrição da carga"), m_description);
        m_circuitId->setText(suggestedCircuitId);
        m_protectionId->setText(suggestedProtectionId);
        m_loadId->setText(suggestedLoadId);
        form->addRow(tr("Terminal da carga"), m_loadTerminal);

        m_power = makeDouble(1.0, 100000000.0, 1000.0, 1);
        m_powerFactor = makeDouble(0.01, 1.0, 0.9, 2);
        m_efficiency = makeDouble(0.01, 1.0, 0.9, 2);
        m_startFactor = makeDouble(1.0, 100.0, 1.0, 1);
        m_length = makeDouble(0.01, 10000.0, 10.0, 2);
        m_section = makeDouble(0.0, 1000.0, 2.5, 2);
        m_minSection = makeDouble(0.1, 1000.0, 2.5, 2);
        m_ambient = makeDouble(-40.0, 100.0, 30.0, 1);
        m_protectionCurrent = makeDouble(0.1, 10000.0, 10.0, 2);
        m_breakingCapacity = makeDouble(0.0, 1000.0, 6.0, 2);
        m_groupedCircuits = new QSpinBox;
        m_groupedCircuits->setRange(1, 6);
        m_curve = new QLineEdit;
        m_motor = new QCheckBox(tr("Carga motorizada"));
        m_neutral = new QCheckBox(tr("Inclui neutro (N)"));
        m_supply = new QComboBox;
        m_supply->addItem(tr("Monofásico 230 V"), static_cast<int>(SupplySystem::SinglePhase230));
        m_supply->addItem(tr("Trifásico 400 V"), static_cast<int>(SupplySystem::ThreePhase400));
        m_method = new QComboBox;
        m_method->addItem(QStringLiteral("B1"), static_cast<int>(InstallationMethod::B1));
        m_method->addItem(QStringLiteral("B2"), static_cast<int>(InstallationMethod::B2));
        m_method->addItem(QStringLiteral("C"), static_cast<int>(InstallationMethod::C));

        form->addRow(tr("Potência (W)"), m_power);
        form->addRow(tr("Fator de potência"), m_powerFactor);
        form->addRow(tr("Rendimento"), m_efficiency);
        form->addRow(tr("Fator de arranque"), m_startFactor);
        form->addRow(tr("Alimentação"), m_supply);
        form->addRow(QString(), m_motor);
        form->addRow(QString(), m_neutral);
        form->addRow(tr("Comprimento do cabo (m)"), m_length);
        form->addRow(tr("Secção instalada (mm²)"), m_section);
        form->addRow(tr("Secção mínima (mm²)"), m_minSection);
        form->addRow(tr("Método de instalação"), m_method);
        form->addRow(tr("Temperatura ambiente (°C)"), m_ambient);
        form->addRow(tr("Circuitos agrupados"), m_groupedCircuits);
        form->addRow(tr("Corrente nominal proteção (A)"), m_protectionCurrent);
        form->addRow(tr("Poder de corte (kA)"), m_breakingCapacity);
        form->addRow(tr("Curva da proteção"), m_curve);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        if (!existing) {
            connect(m_protectionId, &QLineEdit::textEdited, this,
                    [this] { m_protectionIdManuallyEdited = true; });
            connect(m_loadId, &QLineEdit::textEdited, this,
                    [this] { m_loadIdManuallyEdited = true; });
            const auto updateProtectionId = [this] {
                if (m_protectionIdManuallyEdited) return;
                const QString label = uniqueDeviceLabelForTerminal(
                    m_diagram, terminalFromCombo(m_protectionTerminal));
                m_protectionId->setText(label.isEmpty() ? m_suggestedProtectionId : label);
            };
            const auto updateLoadId = [this] {
                if (m_loadIdManuallyEdited) return;
                const QString label = uniqueDeviceLabelForTerminal(
                    m_diagram, terminalFromCombo(m_loadTerminal));
                m_loadId->setText(label.isEmpty() ? m_suggestedLoadId : label);
            };
            connect(m_protectionTerminal, QOverload<int>::of(&QComboBox::currentIndexChanged),
                    this, [updateProtectionId](int) { updateProtectionId(); });
            connect(m_loadTerminal, QOverload<int>::of(&QComboBox::currentIndexChanged),
                    this, [updateLoadId](int) { updateLoadId(); });
            updateProtectionId();
            updateLoadId();
        }

        if (existing) {
            m_circuitId->setText(existing->circuit_id);
            m_circuitId->setReadOnly(true);
            m_protectionId->setText(existing->protection_id);
            m_loadId->setText(existing->load_id);
            m_description->setText(existing->load_description);
            m_power->setValue(existing->load.power_w);
            m_powerFactor->setValue(existing->load.power_factor);
            m_efficiency->setValue(existing->load.efficiency);
            m_startFactor->setValue(existing->load.starting_factor);
            m_length->setValue(existing->cable.length_m);
            m_section->setValue(existing->cable.cross_section_mm2);
            m_minSection->setValue(existing->cable.min_cross_section_mm2);
            m_ambient->setValue(existing->cable.ambient_temperature_c);
            m_groupedCircuits->setValue(existing->cable.grouped_circuits);
            m_protectionCurrent->setValue(existing->protection.rated_current_a);
            m_breakingCapacity->setValue(existing->protection.breaking_capacity_ka);
            m_curve->setText(existing->protection.curve);
            m_motor->setChecked(existing->load.is_motor);
            m_supply->setCurrentIndex(m_supply->findData(static_cast<int>(existing->load.supply)));
            m_neutral->setChecked(existing->load.neutral_required);
            m_method->setCurrentIndex(m_method->findData(static_cast<int>(existing->cable.method)));
        }
        auto updateNeutralAvailability = [this](int) {
            const bool threePhase = m_supply->currentData().toInt()
                == static_cast<int>(SupplySystem::ThreePhase400);
            m_neutral->setEnabled(threePhase);
            if (!threePhase) m_neutral->setChecked(false);
        };
        connect(m_supply, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, updateNeutralAvailability);
        updateNeutralAvailability(m_supply->currentIndex());
        if (m_protectionTerminal->count() == 0 || m_loadTerminal->count() == 0) {
            buttons->button(QDialogButtonBox::Ok)->setEnabled(false);
        }
    }

    CircuitAssignment assignment() const
    {
        CircuitAssignment result;
        result.circuit_id = m_circuitId->text().trimmed();
        result.protection_id = m_protectionId->text().trimmed();
        result.protection_terminal = terminalFromCombo(m_protectionTerminal);
        result.load_id = m_loadId->text().trimmed();
        result.load_description = m_description->text().trimmed();
        result.load_terminal = terminalFromCombo(m_loadTerminal);

        result.load.id = result.load_id;
        result.load.description = result.load_description;
        result.load.power_w = m_power->value();
        result.load.power_factor = m_powerFactor->value();
        result.load.efficiency = m_efficiency->value();
        result.load.starting_factor = m_startFactor->value();
        result.load.is_motor = m_motor->isChecked();
        result.load.supply = static_cast<SupplySystem>(m_supply->currentData().toInt());
        result.load.neutral_required =
            result.load.supply == SupplySystem::ThreePhase400 && m_neutral->isChecked();

        result.cable.id = QStringLiteral("CABO-%1").arg(result.circuit_id);
        result.cable.from_id = result.protection_id;
        result.cable.to_id = result.load_id;
        result.cable.length_m = m_length->value();
        result.cable.cross_section_mm2 = m_section->value();
        result.cable.min_cross_section_mm2 = m_minSection->value();
        result.cable.method = static_cast<InstallationMethod>(m_method->currentData().toInt());
        result.cable.ambient_temperature_c = m_ambient->value();
        result.cable.grouped_circuits = m_groupedCircuits->value();

        result.protection.id = result.protection_id;
        result.protection.rated_current_a = m_protectionCurrent->value();
        result.protection.breaking_capacity_ka = m_breakingCapacity->value();
        result.protection.curve = m_curve->text().trimmed();
        return result;
    }

private:
    static QDoubleSpinBox *makeDouble(double minimum, double maximum,
                                      double value, int decimals)
    {
        auto *spin = new QDoubleSpinBox;
        spin->setRange(minimum, maximum);
        spin->setDecimals(decimals);
        spin->setValue(value);
        return spin;
    }

    Diagram *m_diagram = nullptr;
    QString m_suggestedProtectionId;
    QString m_suggestedLoadId;
    bool m_protectionIdManuallyEdited = false;
    bool m_loadIdManuallyEdited = false;
    QLineEdit *m_circuitId = nullptr;
    QLineEdit *m_protectionId = nullptr;
    QLineEdit *m_loadId = nullptr;
    QLineEdit *m_description = nullptr;
    QComboBox *m_protectionTerminal = nullptr;
    QComboBox *m_loadTerminal = nullptr;
    QDoubleSpinBox *m_power = nullptr;
    QDoubleSpinBox *m_powerFactor = nullptr;
    QDoubleSpinBox *m_efficiency = nullptr;
    QDoubleSpinBox *m_startFactor = nullptr;
    QDoubleSpinBox *m_length = nullptr;
    QDoubleSpinBox *m_section = nullptr;
    QDoubleSpinBox *m_minSection = nullptr;
    QDoubleSpinBox *m_ambient = nullptr;
    QDoubleSpinBox *m_protectionCurrent = nullptr;
    QDoubleSpinBox *m_breakingCapacity = nullptr;
    QSpinBox *m_groupedCircuits = nullptr;
    QLineEdit *m_curve = nullptr;
    QCheckBox *m_motor = nullptr;
    QCheckBox *m_neutral = nullptr;
    QComboBox *m_supply = nullptr;
    QComboBox *m_method = nullptr;
};

} // namespace

CircuitAssignmentDialog::CircuitAssignmentDialog(Diagram &diagram, QWidget *parent)
    : QDialog(parent),
      m_diagram(&diagram),
      m_session(&CircuitAssignmentDocumentSession::forDiagram(diagram))
{
    setWindowTitle(tr("ElectroCAD — Ligações e circuitos"));
    resize(920, 680);

    auto *root = new QVBoxLayout(this);
    root->addWidget(new QLabel(tr("Ligações elétricas da folha ativa"), this));

    auto *terminalRow = new QHBoxLayout;
    m_from_terminal = new QComboBox(this);
    m_to_terminal = new QComboBox(this);
    m_connect_button = new QPushButton(tr("Ligar terminais"), this);
    terminalRow->addWidget(new QLabel(tr("De:"), this));
    terminalRow->addWidget(m_from_terminal, 1);
    terminalRow->addWidget(new QLabel(tr("Para:"), this));
    terminalRow->addWidget(m_to_terminal, 1);
    terminalRow->addWidget(m_connect_button);
    root->addLayout(terminalRow);

    m_topology_status = new QLabel(this);
    root->addWidget(m_topology_status);
    m_connections = new QListWidget(this);
    m_connections->setMinimumHeight(110);
    root->addWidget(m_connections, 1);

    auto *disconnectRow = new QHBoxLayout;
    m_disconnect_button = new QPushButton(tr("Desligar ligação selecionada"), this);
    disconnectRow->addWidget(m_disconnect_button);
    disconnectRow->addStretch();
    root->addLayout(disconnectRow);

    auto *separator = new QFrame(this);
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    root->addWidget(separator);
    root->addWidget(new QLabel(tr("Atribuições de circuitos"), this));

    m_assignment_persistence_status = new QLabel(this);
    root->addWidget(m_assignment_persistence_status);
    m_retry_assignment_persistence = new QPushButton(tr("Tentar guardar novamente"), this);
    root->addWidget(m_retry_assignment_persistence, 0, Qt::AlignLeft);

    m_list = new QListWidget(this);
    m_list->setMinimumHeight(120);
    root->addWidget(m_list, 1);

    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton(tr("Adicionar circuito"), this);
    auto *configureIdentifiers = new QPushButton(tr("Configurar identificadores"), this);
    auto *edit = new QPushButton(tr("Editar"), this);
    auto *remove = new QPushButton(tr("Remover"), this);
    auto *exportButton = new QPushButton(tr("Exportar relatório"), this);
    auto *exportLabelsButton = new QPushButton(tr("Exportar etiquetas CSV"), this);
    auto *close = new QPushButton(tr("Fechar"), this);
    buttons->addWidget(add);
    buttons->addWidget(configureIdentifiers);
    buttons->addWidget(edit);
    buttons->addWidget(remove);
    buttons->addWidget(exportButton);
    buttons->addWidget(exportLabelsButton);
    buttons->addStretch();
    buttons->addWidget(close);
    root->addLayout(buttons);

    connect(m_connect_button, &QPushButton::clicked,
            this, &CircuitAssignmentDialog::connectSelectedTerminals);
    connect(m_disconnect_button, &QPushButton::clicked,
            this, &CircuitAssignmentDialog::disconnectSelectedTerminals);
    connect(m_connections, &QListWidget::itemSelectionChanged, this, [this] {
        const bool topologyEditable = m_session && m_session->editorCommandBridge()
            && !m_session->topology().persistenceError();
        m_disconnect_button->setEnabled(
            m_connections->currentItem() != nullptr && topologyEditable);
    });
    connect(m_retry_assignment_persistence, &QPushButton::clicked,
            this, &CircuitAssignmentDialog::retryAssignmentPersistence);
    connect(&diagram.undoStack(), &QUndoStack::indexChanged, this, [this] {
        reloadAssignments();
        refreshAssignmentPersistenceStatus();
    });
    connect(configureIdentifiers, &QPushButton::clicked, this, [this] {
        QETProject *project = m_diagram ? m_diagram->project() : nullptr;
        if (!project) {
            QMessageBox::warning(this, tr("Identificação indisponível"),
                                 tr("Não foi possível aceder ao projeto."));
            return;
        }
        QString error;
        IdentificationService *service =
            IdentificationPersistence::serviceForProject(*project, &error);
        if (!service) {
            QMessageBox::warning(this, tr("Identificação indisponível"), error);
            return;
        }
        IdentifierConfigurationDialog dialog(*service, this);
        if (dialog.exec() != QDialog::Accepted) return;
        IdentificationService updated = *service;
        updated.setPrefix(QStringLiteral("circuit"), dialog.circuitPrefix());
        updated.setPrefix(QStringLiteral("protection"), dialog.protectionPrefix());
        updated.setPrefix(QStringLiteral("load"), dialog.loadPrefix());
        if (!dialog.isDefault()) {
            updated.setMinimumNextNumber(QStringLiteral("circuit"), dialog.initialNumber());
            updated.setMinimumNextNumber(QStringLiteral("protection"), dialog.initialNumber());
            updated.setMinimumNextNumber(QStringLiteral("load"), dialog.initialNumber());
        }
        if (!IdentificationPersistence::store(*project, updated)) {
            QMessageBox::warning(this, tr("Erro ao guardar"),
                tr("Não foi possível guardar a configuração no projeto. "
                   "A configuração anterior foi mantida."));
            return;
        }
        *service = updated;
        QMessageBox::information(this, tr("Identificadores"),
            tr("Configuração guardada. Os próximos circuitos usarão os novos prefixos; "
               "os identificadores existentes não serão alterados."));
    });
    connect(add, &QPushButton::clicked, this, [this] { addAssignment(); });
    connect(edit, &QPushButton::clicked, this, [this] { editAssignment(); });
    connect(remove, &QPushButton::clicked, this, [this] { removeAssignment(); });
    connect(exportButton, &QPushButton::clicked, this, [this] { exportReport(); });
    connect(exportLabelsButton, &QPushButton::clicked, this, [this] { exportLabels(); });
    connect(close, &QPushButton::clicked, this, [this] {
        if (m_session && m_session->commandBridge()
            && m_session->commandBridge()->hasPendingPersistence()) {
            QMessageBox::warning(this, tr("Gravação pendente"),
                tr("Tenta guardar novamente a última alteração antes de fechar esta janela."));
            return;
        }
        accept();
    });
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this] { editAssignment(); });

    connect(&m_session->topology(), &QetDiagramTopology::refreshed,
            this, [this] { reloadTopology(); });
    m_session->topology().refreshNow();
    reloadAssignments();
    refreshAssignmentPersistenceStatus();
}

void CircuitAssignmentDialog::showForDiagram(Diagram *diagram, QWidget *parent)
{
    if (!diagram) {
        QMessageBox::information(parent, QObject::tr("Circuitos"),
                                 QObject::tr("Não existe uma folha ativa."));
        return;
    }
    auto &session = CircuitAssignmentDocumentSession::forDiagram(*diagram);
    if (!session.assignmentsLoaded() || !session.commandBridge()) {
        QMessageBox::critical(parent, QObject::tr("Circuitos"),
                              session.persistenceError().isEmpty()
                                  ? QObject::tr("Não foi possível iniciar a gestão de circuitos.")
                                  : session.persistenceError());
        return;
    }
    CircuitAssignmentDialog dialog(*diagram, parent);
    dialog.exec();
}

void CircuitAssignmentDialog::reloadTopology()
{
    if (!m_session) return;
    const ElectricalModel &model = m_session->topology().model();

    const TerminalRef previousFrom = terminalFromCombo(m_from_terminal);
    const TerminalRef previousTo = terminalFromCombo(m_to_terminal);
    auto populate = [&model](QComboBox *combo, const TerminalRef &previous) {
        combo->clear();
        int selected = -1;
        for (const TerminalRef &terminal : model.terminals()) {
            combo->addItem(terminalLabel(terminal), terminalData(terminal));
            if (terminal == previous) selected = combo->count() - 1;
        }
        if (selected >= 0) combo->setCurrentIndex(selected);
    };
    populate(m_from_terminal, previousFrom);
    populate(m_to_terminal, previousTo);

    m_connections->clear();
    for (const Connection &connection : model.connections()) {
        auto *item = new QListWidgetItem(
            terminalLabel(connection.from) + QStringLiteral("  ↔  ")
                + terminalLabel(connection.to), m_connections);
        item->setData(Qt::UserRole, connectionData(connection));
    }

    if (m_session->topology().persistenceError()) {
        m_topology_status->setText(
            tr("Erro nos dados elétricos guardados — edição bloqueada para proteger o projeto."));
    } else {
        int invalidAssignments = 0;
        for (const CircuitAssignment &assignment : m_session->editor().assignments()) {
            if (!TopologyCircuitMapper::terminalsConnected(
                    model, assignment.protection_terminal, assignment.load_terminal)) {
                ++invalidAssignments;
            }
        }

        QString status = tr("%1 terminais disponíveis · %2 ligações existentes · revisão %3")
            .arg(model.terminals().size())
            .arg(model.connections().size())
            .arg(m_session->topology().revision());
        if (invalidAssignments > 0) {
            status += tr(" · %1 circuito(s) com ligações inválidas").arg(invalidAssignments);
        }
        m_topology_status->setText(status);
    }
    const bool topologyEditable = m_session->editorCommandBridge()
        && !m_session->topology().persistenceError();
    m_connect_button->setEnabled(m_from_terminal->count() >= 2
                                 && m_to_terminal->count() >= 2
                                 && topologyEditable);
    m_disconnect_button->setEnabled(m_connections->currentItem() != nullptr
                                    && topologyEditable);
}

void CircuitAssignmentDialog::connectSelectedTerminals()
{
    if (!m_session || !m_session->editorCommandBridge()) return;
    const auto result = m_session->editorCommandBridge()->connectTerminals(
        terminalFromCombo(m_from_terminal), terminalFromCombo(m_to_terminal));
    if (result != EditorCommandBridge::EditResult::Success) {
        QString message;
        switch (result) {
        case EditorCommandBridge::EditResult::DiagramUnavailable:
            message = tr("A folha já não está disponível."); break;
        case EditorCommandBridge::EditResult::PersistenceError:
            message = tr("O modelo guardado contém um erro. A edição foi bloqueada."); break;
        case EditorCommandBridge::EditResult::TerminalNotFound:
            message = tr("Um dos terminais já não existe no desenho."); break;
        case EditorCommandBridge::EditResult::SameTerminal:
            message = tr("Seleciona dois terminais diferentes."); break;
        case EditorCommandBridge::EditResult::AlreadyConnected:
            message = tr("Estes terminais já estão ligados."); break;
        default:
            message = tr("Não foi possível criar a ligação."); break;
        }
        QMessageBox::warning(this, tr("Ligação não criada"), message);
    }
    reloadTopology();
}

void CircuitAssignmentDialog::disconnectSelectedTerminals()
{
    if (!m_session || !m_session->editorCommandBridge()) return;
    const auto *item = m_connections->currentItem();
    if (!item) return;
    const QVariantMap data = item->data(Qt::UserRole).toMap();
    const TerminalRef from{data.value(QStringLiteral("fromComponent")).toString().toStdString(),
                           data.value(QStringLiteral("fromTerminal")).toString().toStdString()};
    const TerminalRef to{data.value(QStringLiteral("toComponent")).toString().toStdString(),
                         data.value(QStringLiteral("toTerminal")).toString().toStdString()};
    const auto result = m_session->editorCommandBridge()->disconnectTerminals(from, to);
    if (result != EditorCommandBridge::EditResult::Success) {
        QMessageBox::warning(this, tr("Ligação não removida"),
                             tr("Não foi possível remover a ligação selecionada."));
    }
    reloadTopology();
}

void CircuitAssignmentDialog::exportReport()
{
    if (!m_session) return;

    QString selectedFilter;
    QString path = QFileDialog::getSaveFileName(
        this,
        tr("Exportar relatório de circuitos"),
        QStringLiteral("relatorio-circuitos.md"),
        tr("Markdown (*.md);;CSV (*.csv);;JSON (*.json)"),
        &selectedFilter);
    if (path.isEmpty()) return;

    QStringList errors;
    const CircuitCatalog catalog = DesignReport::catalogFromAssignments(
        m_session->topology().model(),
        m_session->editor().assignments(),
        &errors);
    if (catalog.entries().isEmpty()) {
        QMessageBox::warning(
            this, tr("Relatório não exportado"),
            errors.isEmpty()
                ? tr("Não existem circuitos para exportar.")
                : errors.join(QLatin1Char('\n')));
        return;
    }

    QString extension = QFileInfo(path).suffix().toLower();
    if (extension.isEmpty()) {
        if (selectedFilter.contains(QStringLiteral("CSV"), Qt::CaseInsensitive)) {
            extension = QStringLiteral("csv");
        } else if (selectedFilter.contains(QStringLiteral("JSON"), Qt::CaseInsensitive)) {
            extension = QStringLiteral("json");
        } else {
            extension = QStringLiteral("md");
        }
        path += QStringLiteral(".") + extension;
    }

    QString output;
    if (extension == QStringLiteral("csv")) {
        output = DesignReport::catalogToCsv(catalog);
    } else if (extension == QStringLiteral("json")) {
        output = DesignReport::toJsonText(DesignReport::catalogToJson(catalog));
    } else if (extension == QStringLiteral("md")) {
        output = DesignReport::catalogToMarkdown(catalog);
    } else {
        QMessageBox::warning(
            this, tr("Formato não suportado"),
            tr("Escolhe um ficheiro Markdown (.md), CSV (.csv) ou JSON (.json)."));
        return;
    }

    QSaveFile file(path);
    const QByteArray bytes = output.toUtf8();
    if (!file.open(QIODevice::WriteOnly)
        || file.write(bytes) != bytes.size()
        || !file.commit()) {
        QMessageBox::critical(
            this, tr("Erro ao exportar"),
            tr("Não foi possível gravar o relatório em %1.").arg(path));
        return;
    }

    QString message = tr("Relatório exportado com %1 circuito(s).").arg(catalog.entries().size());
    if (!errors.isEmpty()) {
        message += QStringLiteral("\n\n")
            + tr("Alguns circuitos foram ignorados:")
            + QStringLiteral("\n") + errors.join(QLatin1Char('\n'));
    }
    QMessageBox::information(this, tr("Exportação concluída"), message);
}

void CircuitAssignmentDialog::exportLabels()
{
    if (!m_session) return;
    m_session->topology().refreshNow();

    QString path = QFileDialog::getSaveFileName(
        this,
        tr("Exportar etiquetas de circuitos"),
        QStringLiteral("etiquetas-circuitos.csv"),
        tr("CSV (*.csv)"));
    if (path.isEmpty()) return;
    if (QFileInfo(path).suffix().isEmpty()) path += QStringLiteral(".csv");

    QVector<CircuitAssignment> connectedAssignments;
    QStringList topologyErrors;
    const ElectricalModel &model = m_session->topology().model();
    for (const CircuitAssignment &assignment : m_session->editor().assignments()) {
        QString topologyError;
        if (!TopologyCircuitMapper::terminalsConnected(
                model, assignment.protection_terminal, assignment.load_terminal,
                &topologyError)) {
            topologyErrors.append(tr("Circuito %1: %2").arg(assignment.circuit_id, topologyError));
            continue;
        }
        connectedAssignments.append(assignment);
    }

    QStringList validationErrors;
    const QVector<LabelRecord> records =
        LabelExport::fromAssignments(connectedAssignments, &validationErrors);
    QStringList errors = topologyErrors;
    errors.append(validationErrors);
    if (records.isEmpty()) {
        QMessageBox::warning(
            this, tr("Etiquetas não exportadas"),
            errors.isEmpty() ? tr("Não existem etiquetas para exportar.")
                             : errors.join(QLatin1Char('\n')));
        return;
    }

    LabelExportOptions options;
    options.delimiter = CsvDelimiter::Semicolon;
    options.utf8_bom = true;
    const QByteArray bytes = LabelExport::toBytes(records, options);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(bytes) != bytes.size()
        || !file.commit()) {
        QMessageBox::critical(
            this, tr("Erro ao exportar etiquetas"),
            tr("Não foi possível gravar o ficheiro em %1.").arg(path));
        return;
    }

    QString message = tr("Foram exportadas %1 etiquetas para %2.")
        .arg(records.size()).arg(path);
    if (!errors.isEmpty()) {
        message += QStringLiteral("\n\n")
            + tr("Foram ignorados circuitos inválidos:")
            + QStringLiteral("\n") + errors.join(QLatin1Char('\n'));
    }
    QMessageBox::information(this, tr("Exportação concluída"), message);
}

void CircuitAssignmentDialog::reloadAssignments()
{
    m_list->clear();
    if (!m_session) return;
    for (const CircuitAssignment &assignment : m_session->editor().assignments()) {
        auto *item = new QListWidgetItem(
            QStringLiteral("%1  —  %2  (%3)")
                .arg(assignment.circuit_id, assignment.load_description, assignment.load_id),
            m_list);
        item->setData(Qt::UserRole, assignment.circuit_id);
    }
    if (m_list->count() > 0) m_list->setCurrentRow(0);
}

void CircuitAssignmentDialog::reject()
{
    if (m_session && m_session->commandBridge()
        && m_session->commandBridge()->hasPendingPersistence()) {
        QMessageBox::warning(this, tr("Gravação pendente"),
            tr("A última alteração ainda não foi guardada. Usa 'Tentar guardar novamente' antes de sair."));
        return;
    }
    QDialog::reject();
}

void CircuitAssignmentDialog::closeEvent(QCloseEvent *event)
{
    if (m_session && m_session->commandBridge()
        && m_session->commandBridge()->hasPendingPersistence()) {
        QMessageBox::warning(this, tr("Gravação pendente"),
            tr("A última alteração ainda não foi guardada. Usa 'Tentar guardar novamente' antes de fechar."));
        event->ignore();
        return;
    }
    QDialog::closeEvent(event);
}

void CircuitAssignmentDialog::refreshAssignmentPersistenceStatus()
{
    const bool pending = m_session && m_session->commandBridge()
        && m_session->commandBridge()->hasPendingPersistence();
    m_assignment_persistence_status->setText(pending
        ? tr("AVISO: existe uma alteração no histórico ainda não gravada no projeto. Tenta guardar novamente antes de fechar o projeto.")
        : tr("Atribuições de circuitos guardadas."));
    m_assignment_persistence_status->setStyleSheet(pending
        ? QStringLiteral("color: #b45309; font-weight: 600;") : QString());
    m_retry_assignment_persistence->setVisible(pending);
}

void CircuitAssignmentDialog::retryAssignmentPersistence()
{
    if (!m_session || !m_session->commandBridge()) return;
    QString error;
    if (!m_session->commandBridge()->retryPendingPersistence(&error)) {
        QMessageBox::warning(this, tr("Gravação pendente"), error);
    }
    refreshAssignmentPersistenceStatus();
}

void CircuitAssignmentDialog::addAssignment()
{
    m_session->topology().refreshNow();

    QETProject *project = m_diagram ? m_diagram->project() : nullptr;
    if (!project) {
        QMessageBox::warning(this, tr("Identificação indisponível"),
                             tr("Não foi possível aceder ao projeto para gerar identificadores."));
        return;
    }

    QString identifierError;
    IdentificationService *identifiers =
        IdentificationPersistence::serviceForProject(*project, &identifierError);
    if (!identifiers) {
        QMessageBox::warning(this, tr("Identificação indisponível"),
                             identifierError.isEmpty()
                                 ? tr("Não foi possível recuperar a numeração do projeto.")
                                 : identifierError);
        return;
    }

    const auto allocateUnique = [this, identifiers](
        const QString &kind, auto valueForAssignment) {
        const auto &assignments = m_session->editor().assignments();
        for (int attempt = 0; attempt < 10000; ++attempt) {
            const QString candidate = identifiers->next(kind);
            if (candidate.isEmpty()) return QString{};
            const bool alreadyUsed = std::any_of(
                assignments.cbegin(), assignments.cend(),
                [&candidate, valueForAssignment](const CircuitAssignment &assignment) {
                    return valueForAssignment(assignment) == candidate;
                });
            if (!alreadyUsed) return candidate;
        }
        return QString{};
    };

    const QString circuitId = allocateUnique(
        QStringLiteral("circuit"),
        [](const CircuitAssignment &assignment) { return assignment.circuit_id; });
    const QString protectionId = allocateUnique(
        QStringLiteral("protection"),
        [](const CircuitAssignment &assignment) { return assignment.protection_id; });
    const QString loadId = allocateUnique(
        QStringLiteral("load"),
        [](const CircuitAssignment &assignment) { return assignment.load_id; });

    if (circuitId.isEmpty() || protectionId.isEmpty() || loadId.isEmpty()) {
        QMessageBox::warning(this, tr("Numeração esgotada"),
                             tr("Não foi possível gerar identificadores únicos para o novo circuito."));
        return;
    }

    CircuitAssignmentForm form(
        m_session->topology().model(), nullptr, this, m_diagram,
        circuitId, protectionId, loadId);
    if (form.exec() != QDialog::Accepted) return;
    QString error;
    if (!m_session->commandBridge()->add(form.assignment(), &error)) {
        QMessageBox::warning(this, tr("Não foi possível adicionar"), error);
        return;
    }
    reloadAssignments();
    refreshAssignmentPersistenceStatus();
}

void CircuitAssignmentDialog::editAssignment()
{
    const auto *item = m_list->currentItem();
    if (!item) return;
    const QString id = item->data(Qt::UserRole).toString();
    const CircuitAssignment *existing = m_session->editor().find(id);
    if (!existing) return;

    m_session->topology().refreshNow();
    CircuitAssignmentForm form(m_session->topology().model(), existing, this, m_diagram);
    if (form.exec() != QDialog::Accepted) return;
    QString error;
    if (!m_session->commandBridge()->update(form.assignment(), &error)) {
        QMessageBox::warning(this, tr("Não foi possível editar"), error);
        return;
    }
    reloadAssignments();
    refreshAssignmentPersistenceStatus();
}

void CircuitAssignmentDialog::removeAssignment()
{
    const auto *item = m_list->currentItem();
    if (!item) return;
    const QString id = item->data(Qt::UserRole).toString();
    if (QMessageBox::question(this, tr("Remover circuito"),
                              tr("Pretende remover o circuito %1?").arg(id))
        != QMessageBox::Yes) {
        return;
    }
    QString error;
    if (!m_session->commandBridge()->remove(id, &error)) {
        QMessageBox::warning(this, tr("Não foi possível remover"), error);
        return;
    }
    reloadAssignments();
    refreshAssignmentPersistenceStatus();
}

} // namespace electrocad
