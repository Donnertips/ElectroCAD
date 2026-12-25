/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "identificationpersistence.h"

#include "dataBase/projectdatabase.h"
#include "qetproject.h"

#include <QDomDocument>
#include <QJsonDocument>
#include <QXmlStreamReader>
#include <QObject>
#include <QVariant>

#include <utility>

namespace electrocad {
namespace {

const QString kIdentifiersTag = QStringLiteral("electrocad-identifiers");
const char kProjectSessionProperty[] = "_electrocad_identification_project_session";

class ProjectIdentificationSession final : public QObject {
public:
    explicit ProjectIdentificationSession(QObject *parent) : QObject(parent) {}

    IdentificationService service;
    bool valid = true;
    QString error;
};

ProjectIdentificationSession *projectSession(QETProject &project, bool create)
{
    QObject *existing = project.property(kProjectSessionProperty).value<QObject *>();
    if (existing) {
        return static_cast<ProjectIdentificationSession *>(existing);
    }
    if (!create) {
        return nullptr;
    }

    auto *session = new ProjectIdentificationSession(&project);
    const auto status = IdentificationPersistence::load(project, &session->service);
    if (status == IdentificationPersistence::Status::Invalid) {
        session->valid = false;
        session->error = QStringLiteral(
            "Os identificadores ElectroCAD guardados no projeto estão corrompidos ou duplicados.");
    }
    project.setProperty(kProjectSessionProperty,
                        QVariant::fromValue(static_cast<QObject *>(session)));
    return session;
}

QString projectOwner()
{
    return QString::fromLatin1(projectDataBase::project_owner);
}

bool isIdentifiersBlock(const QString &xml)
{
    QXmlStreamReader reader(xml);
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement()) {
            return reader.name() == kIdentifiersTag;
        }
    }
    return false;
}

bool parseIdentifiersBlock(const QString &xml, IdentificationService *service)
{
    if (!service) {
        return false;
    }
    QDomDocument document;
    if (!document.setContent(xml)) {
        return false;
    }
    const QDomElement root = document.documentElement();
    if (root.isNull() || root.tagName() != kIdentifiersTag) {
        return false;
    }
    const QJsonDocument json = QJsonDocument::fromJson(root.text().toUtf8());
    return json.isObject() && service->restore(json.object());
}

QString makeIdentifiersBlock(const IdentificationService &service)
{
    QDomDocument document;
    QDomElement root = document.createElement(kIdentifiersTag);
    root.appendChild(document.createTextNode(QString::fromUtf8(
        QJsonDocument(service.toJson()).toJson(QJsonDocument::Compact))));
    document.appendChild(root);
    return document.toString(-1);
}

} // namespace

bool IdentificationPersistence::validateProject(QETProject &project, QString *error)
{
    IdentificationService validation;
    const Status status = load(project, &validation);
    if (status == Status::Invalid) {
        if (error) {
            *error = QStringLiteral(
                "Os identificadores ElectroCAD guardados no projeto estão corrompidos ou duplicados.");
        }
        return false;
    }
    return true;
}

IdentificationPersistence::Status IdentificationPersistence::load(
    QETProject &project, IdentificationService *service)
{
    if (!service || !project.dataBase()) {
        return Status::NotFound;
    }

    const QStringList blocks =
        project.dataBase()->foreignBlocks(projectOwner());
    bool found = false;
    IdentificationService restored;
    for (const QString &block : blocks) {
        if (!isIdentifiersBlock(block)) {
            continue;
        }
        if (found || !parseIdentifiersBlock(block, &restored)) {
            return Status::Invalid;
        }
        found = true;
    }
    if (!found) {
        return Status::NotFound;
    }

    *service = std::move(restored);
    return Status::Restored;
}

bool IdentificationPersistence::store(
    QETProject &project, const IdentificationService &service)
{
    if (!project.dataBase()) {
        return false;
    }

    projectDataBase *database = project.dataBase();
    const QString owner = projectOwner();
    const QStringList existing = database->foreignBlocks(owner);
    QStringList preserved;
    bool found = false;
    for (const QString &block : existing) {
        if (!isIdentifiersBlock(block)) {
            preserved.append(block);
            continue;
        }
        IdentificationService validation;
        if (found || !parseIdentifiersBlock(block, &validation)) {
            return false;
        }
        found = true;
    }

    preserved.append(makeIdentifiersBlock(service));
    return database->storeForeignBlocks(owner, preserved);
}

IdentificationService *IdentificationPersistence::serviceForProject(
    QETProject &project, QString *error)
{
    ProjectIdentificationSession *session = projectSession(project, true);
    if (!session->valid) {
        if (error) {
            *error = session->error;
        }
        return nullptr;
    }
    return &session->service;
}

bool IdentificationPersistence::storeForProject(QETProject &project, QString *error)
{
    ProjectIdentificationSession *session = projectSession(project, false);
    if (!session) {
        return true;
    }
    if (!session->valid) {
        if (error) {
            *error = session->error;
        }
        return false;
    }
    if (!store(project, session->service)) {
        if (error) {
            *error = QStringLiteral(
                "Não foi possível atualizar o bloco de identificadores ElectroCAD do projeto.");
        }
        return false;
    }
    return true;
}

} // namespace electrocad
