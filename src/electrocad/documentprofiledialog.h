/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "documentprofile.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QTextEdit;
class QLabel;

namespace electrocad {

class DocumentProfileDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DocumentProfileDialog(QWidget *parent = nullptr);

private:
    void loadTemplate(int index);
    void updatePreview();
    bool saveProfile();

    CompanyDocumentProfile m_profile;
    QVector<DocumentTemplateProfile> m_originalTemplates;
    int m_selectedTemplate = -1;
    QLineEdit *m_displayName = nullptr;
    QLineEdit *m_legalName = nullptr;
    QLineEdit *m_taxId = nullptr;
    QLineEdit *m_address = nullptr;
    QLineEdit *m_phone = nullptr;
    QLineEdit *m_email = nullptr;
    QLineEdit *m_website = nullptr;
    QLineEdit *m_logoPath = nullptr;
    QLineEdit *m_primaryColor = nullptr;
    QLineEdit *m_companyAccent = nullptr;
    QComboBox *m_templateChoice = nullptr;
    QLineEdit *m_templateName = nullptr;
    QComboBox *m_pageSize = nullptr;
    QComboBox *m_orientation = nullptr;
    QCheckBox *m_showLogo = nullptr;
    QCheckBox *m_showCompany = nullptr;
    QLineEdit *m_templateAccent = nullptr;
    QLineEdit *m_header = nullptr;
    QLineEdit *m_footer = nullptr;
    QLabel *m_preview = nullptr;
};

} // namespace electrocad
