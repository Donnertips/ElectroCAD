/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "identificationpersistence.h"

#include "dataBase/projectdatabase.h"
#include "qetproject.h"

#include <QDomDocument>
#include <QJsonDocument>
#include <QXmlStreamReader>

#include <utility>

namespace electrocad {
namespace {

const QString kIdentifiersTag = QStringLiteral("electrocad-identifiers");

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
    database->storeForeignBlocks(owner, preserved);
    return true;
}

} // namespace electrocad
