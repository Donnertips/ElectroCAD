/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentprofiledialog.h"

#include "documentprofilestore.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QVBoxLayout>

namespace electrocad {
namespace {

struct TemplateDefault {
    const char *id;
    const char *type;
    const char *name;
};

const TemplateDefault defaults[] = {
    {"quotation-default", "quotation", "Orçamento comercial"},
    {"schematic-default", "electrical_schematic", "Esquema elétrico"},
    {"cover-default", "project_cover", "Capa de projeto"},
    {"bom-default", "bill_of_materials", "Lista de materiais"},
    {"report-default", "technical_report", "Relatório técnico"},
    {"layout-default", "panel_layout", "Layout do quadro"}
};

void addTemplateDefaults(CompanyDocumentProfile &profile)
{
    for (const TemplateDefault &item : defaults) {
        DocumentTemplateProfile value;
        value.id = QString::fromLatin1(item.id);
        value.documentType = QString::fromLatin1(item.type);
        value.displayName = QString::fromUtf8(item.name);
        profile.templates.append(value);
    }
}

} // namespace

DocumentProfileDialog::DocumentProfileDialog(QWidget *parent)
    : QDialog(parent)
{
    QSettings settings;
    QString organizationId = settings.value(QStringLiteral("electrocad/organization_id"),
                                             QStringLiteral("default")).toString();
    DocumentProfileStore store;
    QString error;
    if (!store.load(organizationId, &m_profile, &error)) {
        m_profile.organizationId = organizationId;
        m_profile.displayName = QStringLiteral("A minha empresa");
        addTemplateDefaults(m_profile);
    } else if (m_profile.templates.isEmpty()) {
        addTemplateDefaults(m_profile);
    }
    m_originalTemplates = m_profile.templates;

    setWindowTitle(tr("Identidade e modelos documentais — ElectroCAD"));
    setMinimumSize(760, 620);
    setModal(true);
    // Derive the dialog styling from the active application palette so this
    // editor remains legible in both ElectroCAD light and dark themes.
    const QPalette activePalette = palette();
    const QString windowColor = activePalette.color(QPalette::Window).name();
    const QString textColor = activePalette.color(QPalette::WindowText).name();
    const QString baseColor = activePalette.color(QPalette::Base).name();
    const QString borderColor = activePalette.color(QPalette::Mid).name();
    const QString accentColor = activePalette.color(QPalette::Highlight).name();
    const QString accentTextColor = activePalette.color(QPalette::HighlightedText).name();
    const QString headerColor = activePalette.color(QPalette::Button).name();
    const QString headerTextColor = activePalette.color(QPalette::ButtonText).name();
    setStyleSheet(QStringLiteral(
        "QDialog { background: %1; color: %2; }"
        "QLabel#header { background: %3; color: %4; padding: 18px; font-size: 18px; font-weight: 600; }"
        "QTabWidget::pane { border: 1px solid %5; background: %6; }"
        "QPushButton { padding: 7px 16px; border: 1px solid %5; border-radius: 4px; background: %6; color: %2; }"
        "QPushButton#save { background: %7; color: %8; font-weight: 600; border: 0; }"
        "QLineEdit, QComboBox, QTextEdit { padding: 6px; border: 1px solid %5; border-radius: 3px; background: %6; color: %2; }")
        .arg(windowColor, textColor, headerColor, headerTextColor, borderColor,
             baseColor, accentColor, accentTextColor));

    auto *root = new QVBoxLayout(this);
    auto *header = new QLabel(tr("DOCUMENTOS DA EMPRESA"));
    header->setObjectName(QStringLiteral("header"));
    root->addWidget(header);

    auto *tabs = new QTabWidget(this);
    root->addWidget(tabs, 1);

    auto *companyPage = new QWidget(tabs);
    auto *companyForm = new QFormLayout(companyPage);
    m_displayName = new QLineEdit(m_profile.displayName, companyPage);
    m_legalName = new QLineEdit(m_profile.legalName, companyPage);
    m_taxId = new QLineEdit(m_profile.taxId, companyPage);
    m_address = new QLineEdit(m_profile.address, companyPage);
    m_phone = new QLineEdit(m_profile.phone, companyPage);
    m_email = new QLineEdit(m_profile.email, companyPage);
    m_website = new QLineEdit(m_profile.website, companyPage);
    m_logoPath = new QLineEdit(m_profile.logoPath, companyPage);
    m_primaryColor = new QLineEdit(m_profile.primaryColor, companyPage);
    m_companyAccent = new QLineEdit(m_profile.accentColor, companyPage);
    companyForm->addRow(tr("Nome comercial"), m_displayName);
    companyForm->addRow(tr("Razão social"), m_legalName);
    companyForm->addRow(tr("NIF"), m_taxId);
    companyForm->addRow(tr("Morada"), m_address);
    companyForm->addRow(tr("Telefone"), m_phone);
    companyForm->addRow(tr("E-mail"), m_email);
    companyForm->addRow(tr("Website"), m_website);

    auto *logoRow = new QWidget(companyPage);
    auto *logoLayout = new QHBoxLayout(logoRow);
    logoLayout->setContentsMargins(0, 0, 0, 0);
    logoLayout->addWidget(m_logoPath, 1);
    auto *browseLogo = new QPushButton(tr("Procurar…"), logoRow);
    logoLayout->addWidget(browseLogo);
    connect(browseLogo, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Selecionar logótipo"), m_logoPath->text(),
            tr("Imagens (*.png *.jpg *.jpeg *.svg *.bmp)"));
        if (!path.isEmpty()) m_logoPath->setText(path);
    });
    companyForm->addRow(tr("Logótipo"), logoRow);
    companyForm->addRow(tr("Cor principal (hex)"), m_primaryColor);
    companyForm->addRow(tr("Cor de destaque (hex)"), m_companyAccent);
    tabs->addTab(companyPage, tr("Empresa"));

    auto *templatePage = new QWidget(tabs);
    auto *templateLayout = new QVBoxLayout(templatePage);
    auto *templateForm = new QFormLayout();
    m_templateChoice = new QComboBox(templatePage);
    for (const DocumentTemplateProfile &item : m_profile.templates)
        m_templateChoice->addItem(item.displayName, item.id);
    m_templateName = new QLineEdit(templatePage);
    m_pageSize = new QComboBox(templatePage);
    m_pageSize->addItems({QStringLiteral("A4"), QStringLiteral("A3"), QStringLiteral("Letter")});
    m_orientation = new QComboBox(templatePage);
    m_orientation->addItem(tr("Vertical"), QStringLiteral("portrait"));
    m_orientation->addItem(tr("Horizontal"), QStringLiteral("landscape"));
    m_showLogo = new QCheckBox(tr("Mostrar logótipo"), templatePage);
    m_showCompany = new QCheckBox(tr("Mostrar dados da empresa"), templatePage);
    m_templateAccent = new QLineEdit(templatePage);
    m_header = new QLineEdit(templatePage);
    m_footer = new QLineEdit(templatePage);
    templateForm->addRow(tr("Tipo de documento"), m_templateChoice);
    templateForm->addRow(tr("Nome do modelo"), m_templateName);
    templateForm->addRow(tr("Formato de página"), m_pageSize);
    templateForm->addRow(tr("Orientação"), m_orientation);
    templateForm->addRow(QString(), m_showLogo);
    templateForm->addRow(QString(), m_showCompany);
    templateForm->addRow(tr("Cor de destaque (hex)"), m_templateAccent);
    templateForm->addRow(tr("Cabeçalho"), m_header);
    templateForm->addRow(tr("Rodapé"), m_footer);
    templateLayout->addLayout(templateForm);

    m_preview = new QLabel(templatePage);
    m_preview->setMinimumHeight(100);
    m_preview->setWordWrap(true);
    m_preview->setStyleSheet(QStringLiteral(
        "QLabel { background: %1; border: 1px solid %2; border-left: 6px solid %3; "
        "padding: 14px; color: %4; }")
        .arg(baseColor, borderColor, accentColor, textColor));
    templateLayout->addWidget(m_preview);
    templateLayout->addStretch(1);
    tabs->addTab(templatePage, tr("Modelos"));

    connect(m_templateChoice, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &DocumentProfileDialog::loadTemplate);
    connect(m_displayName, &QLineEdit::textChanged, this, &DocumentProfileDialog::updatePreview);
    connect(m_templateName, &QLineEdit::textChanged, this, &DocumentProfileDialog::updatePreview);
    connect(m_header, &QLineEdit::textChanged, this, &DocumentProfileDialog::updatePreview);
    connect(m_footer, &QLineEdit::textChanged, this, &DocumentProfileDialog::updatePreview);
    loadTemplate(0);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    auto *save = buttons->addButton(tr("Guardar"), QDialogButtonBox::AcceptRole);
    save->setObjectName(QStringLiteral("save"));
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, [this]() {
        if (saveProfile()) accept();
    });
    root->addWidget(buttons);
}

void DocumentProfileDialog::loadTemplate(int index)
{
    if (index < 0 || index >= m_profile.templates.size()) return;
    if (m_selectedTemplate >= 0 && m_selectedTemplate < m_profile.templates.size()
        && m_templateName && !m_templateName->text().isNull()) {
        // Save the previous selection into the in-memory profile before switching.
        DocumentTemplateProfile &previous = m_profile.templates[m_selectedTemplate];
        previous.displayName = m_templateName->text();
        previous.pageSize = m_pageSize->currentText();
        previous.orientation = m_orientation->currentData().toString();
        previous.showLogo = m_showLogo->isChecked();
        previous.showCompanyDetails = m_showCompany->isChecked();
        previous.accentColor = m_templateAccent->text();
        previous.headerText = m_header->text();
        previous.footerText = m_footer->text();
    }
    m_selectedTemplate = index;
    const DocumentTemplateProfile &item = m_profile.templates[index];
    m_templateName->setText(item.displayName);
    m_pageSize->setCurrentText(item.pageSize);
    m_orientation->setCurrentIndex(m_orientation->findData(item.orientation));
    m_showLogo->setChecked(item.showLogo);
    m_showCompany->setChecked(item.showCompanyDetails);
    m_templateAccent->setText(item.accentColor);
    m_header->setText(item.headerText);
    m_footer->setText(item.footerText);
    updatePreview();
}

void DocumentProfileDialog::updatePreview()
{
    if (!m_preview) return;
    m_preview->setText(QStringLiteral("<b>%1</b><br>%2<br><span style='color:#7B8794'>%3</span>")
        .arg(m_templateName->text().toHtmlEscaped(),
             m_displayName->text().toHtmlEscaped(),
             m_footer->text().toHtmlEscaped()));
}

bool DocumentProfileDialog::saveProfile()
{
    if (m_selectedTemplate >= 0 && m_selectedTemplate < m_profile.templates.size()) {
        DocumentTemplateProfile &item = m_profile.templates[m_selectedTemplate];
        item.displayName = m_templateName->text().trimmed();
        item.pageSize = m_pageSize->currentText();
        item.orientation = m_orientation->currentData().toString();
        item.showLogo = m_showLogo->isChecked();
        item.showCompanyDetails = m_showCompany->isChecked();
        item.accentColor = m_templateAccent->text().trimmed();
        item.headerText = m_header->text();
        item.footerText = m_footer->text();
    }
    for (int index = 0; index < m_profile.templates.size(); ++index) {
        if (index >= m_originalTemplates.size()) {
            m_profile.templates[index].revision = 1;
        } else if (m_profile.templates[index].toJson() != m_originalTemplates[index].toJson()) {
            m_profile.templates[index].revision = m_originalTemplates[index].revision + 1;
        }
    }
    m_profile.displayName = m_displayName->text().trimmed();
    m_profile.legalName = m_legalName->text().trimmed();
    m_profile.taxId = m_taxId->text().trimmed();
    m_profile.address = m_address->text().trimmed();
    m_profile.phone = m_phone->text().trimmed();
    m_profile.email = m_email->text().trimmed();
    m_profile.website = m_website->text().trimmed();
    m_profile.logoPath = m_logoPath->text().trimmed();
    m_profile.primaryColor = m_primaryColor->text().trimmed();
    m_profile.accentColor = m_companyAccent->text().trimmed();

    QString error;
    if (!m_profile.isValid(&error)) {
        QMessageBox::warning(this, tr("Dados inválidos"), error);
        return false;
    }
    QSettings settings;
    settings.setValue(QStringLiteral("electrocad/organization_id"), m_profile.organizationId);
    DocumentProfileStore store;
    if (!store.save(m_profile, &error)) {
        QMessageBox::critical(this, tr("Erro ao guardar"), error);
        return false;
    }
    return true;
}

} // namespace electrocad
