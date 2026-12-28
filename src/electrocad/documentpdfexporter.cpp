/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentpdfexporter.h"

#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QRectF>
#include <QStringList>
#include <QTextLayout>
#include <QTextOption>

namespace electrocad {
namespace {

bool fail(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}

QString documentTitle(const QString &type)
{
    if (type == QLatin1String("quotation")) return QStringLiteral("Orçamento");
    if (type == QLatin1String("electrical_schematic")) return QStringLiteral("Esquema elétrico");
    if (type == QLatin1String("project_cover")) return QStringLiteral("Capa do projeto");
    if (type == QLatin1String("bill_of_materials")) return QStringLiteral("Lista de materiais");
    if (type == QLatin1String("technical_report")) return QStringLiteral("Relatório técnico");
    if (type == QLatin1String("panel_layout")) return QStringLiteral("Layout do quadro");
    return QStringLiteral("Documento técnico");
}

QString jsonDisplayValue(const QJsonValue &value)
{
    if (value.isString()) return value.toString();
    if (value.isBool()) return value.toBool() ? QStringLiteral("Sim") : QStringLiteral("Não");
    if (value.isDouble()) return QString::number(value.toDouble(), 'f', 2);
    if (value.isArray()) return QStringLiteral("%1 registos").arg(value.toArray().size());
    if (value.isObject()) return QStringLiteral("—");
    return {};
}

} // namespace

bool DocumentPdfExporter::exportSnapshot(const DocumentSnapshot &snapshot,
                                         const QString &filePath,
                                         QString *error) const
{
    if (!snapshot.isValid(error)) {
        return false;
    }
    if (filePath.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("PDF output path is required."));
    }

    const QString pageSizeName = snapshot.templateProfile.value(QStringLiteral("page_size"))
                                     .toString(QStringLiteral("A4"));
    QPageSize pageSize = QPageSize(QPageSize::A4);
    if (pageSizeName == QLatin1String("A3")) pageSize = QPageSize(QPageSize::A3);
    else if (pageSizeName == QLatin1String("Letter")) pageSize = QPageSize(QPageSize::Letter);

    const QString orientation = snapshot.templateProfile.value(QStringLiteral("orientation"))
                                    .toString(QStringLiteral("portrait"));
    const QPageLayout::Orientation pageOrientation =
        orientation == QLatin1String("landscape")
            ? QPageLayout::Landscape : QPageLayout::Portrait;

    QPdfWriter writer(filePath);
    writer.setResolution(96);
    writer.setCreator(QStringLiteral("ElectroCAD"));
    writer.setTitle(documentTitle(snapshot.documentType) + QStringLiteral(" — ")
                    + snapshot.documentId);
    writer.setPageLayout(QPageLayout(pageSize, pageOrientation, QMarginsF(16, 16, 16, 18),
                                     QPageLayout::Millimeter));

    QPainter painter;
    if (!painter.begin(&writer)) {
        return fail(error, QStringLiteral("Could not initialize the PDF painter."));
    }

    const QColor navy(snapshot.companyProfile.value(QStringLiteral("primary_color"))
                          .toString(QStringLiteral("#17324D")));
    const QColor accent(snapshot.templateProfile.value(QStringLiteral("accent_color"))
                            .toString(snapshot.companyProfile.value(QStringLiteral("accent_color"))
                                          .toString(QStringLiteral("#F2C94C"))));
    if (!navy.isValid() || !accent.isValid()) {
        painter.end();
        return fail(error, QStringLiteral("Document brand colors are invalid."));
    }

    const QRect page = painter.viewport();
    const qreal left = page.left() + 55;
    const qreal right = page.right() - 55;
    const qreal width = right - left;
    const qreal top = page.top() + 50;
    const qreal bottom = page.bottom() - 58;
    qreal y = top;

    QFont bodyFont(QStringLiteral("Arial"), 10);
    QFont smallFont(QStringLiteral("Arial"), 8);
    QFont headingFont(QStringLiteral("Arial"), 20, QFont::Bold);
    QFont sectionFont(QStringLiteral("Arial"), 11, QFont::Bold);

    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(navy);
    painter.fillRect(QRectF(left, y, width, 7), accent);
    y += 34;

    const QString companyName = snapshot.companyProfile.value(QStringLiteral("display_name")).toString();
    const bool showLogo = snapshot.templateProfile.value(QStringLiteral("show_logo")).toBool(true);
    const QString logoPath = snapshot.companyProfile.value(QStringLiteral("logo_path")).toString();
    qreal titleWidth = width;
    if (showLogo && !logoPath.isEmpty()) {
        const QImage logo(logoPath);
        if (!logo.isNull()) {
            const QRectF logoRect(right - 118, y - 28, 108, 58);
            painter.drawImage(logoRect, logo.scaled(logoRect.size().toSize(),
                                                    Qt::KeepAspectRatio,
                                                    Qt::SmoothTransformation));
            titleWidth -= 132;
        }
    }

    painter.setFont(headingFont);
    painter.drawText(QRectF(left, y, titleWidth, 36), Qt::AlignLeft | Qt::AlignVCenter,
                     documentTitle(snapshot.documentType));
    y += 42;

    painter.setFont(bodyFont);
    painter.setPen(navy);
    if (!companyName.isEmpty()) {
        painter.drawText(QRectF(left, y, width, 22), Qt::AlignLeft | Qt::AlignVCenter, companyName);
        y += 22;
    }
    const QString legalName = snapshot.companyProfile.value(QStringLiteral("legal_name")).toString();
    const QString taxId = snapshot.companyProfile.value(QStringLiteral("tax_id")).toString();
    const QString address = snapshot.companyProfile.value(QStringLiteral("address")).toString();
    QStringList contactParts;
    const auto appendContact = [&contactParts](const QString &item) {
        if (!item.trimmed().isEmpty()) {
            contactParts.append(item);
        }
    };
    appendContact(legalName);
    appendContact(taxId.isEmpty() ? QString() : QStringLiteral("NIF: ") + taxId);
    appendContact(address);
    appendContact(snapshot.companyProfile.value(QStringLiteral("email")).toString());
    appendContact(snapshot.companyProfile.value(QStringLiteral("phone")).toString());
    const QString contacts = contactParts.join(QStringLiteral("  |  "));
    if (snapshot.templateProfile.value(QStringLiteral("show_company_details")).toBool(true)
        && !contacts.isEmpty()) {
        painter.setFont(smallFont);
        painter.drawText(QRectF(left, y, width, 32), Qt::TextWordWrap, contacts);
        y += 38;
    }

    const QString headerText = snapshot.templateProfile.value(QStringLiteral("header_text")).toString();
    if (!headerText.isEmpty()) {
        painter.setFont(bodyFont);
        painter.drawText(QRectF(left, y, width, 34), Qt::TextWordWrap, headerText);
        y += 40;
    }

    painter.setPen(accent);
    painter.drawLine(QPointF(left, y), QPointF(right, y));
    y += 22;

    const QString footer = snapshot.templateProfile.value(QStringLiteral("footer_text")).toString();
    int pageNumber = 1;
    const auto paintPageFooter = [&]() {
        painter.setPen(accent);
        painter.drawLine(QPointF(left, bottom + 10), QPointF(right, bottom + 10));
        painter.setFont(smallFont);
        painter.setPen(navy);
        if (!footer.isEmpty()) {
            painter.drawText(QRectF(left, bottom - 12, width, 18),
                             Qt::AlignLeft | Qt::AlignVCenter, footer);
        }
        painter.drawText(QRectF(left, bottom + 14, width, 18), Qt::AlignRight,
                         snapshot.documentId + QStringLiteral("  •  %1").arg(pageNumber));
    };
    const auto startNewPage = [&]() {
        paintPageFooter();
        writer.newPage();
        ++pageNumber;
        y = top;
    };
    const auto ensureSpace = [&](qreal requiredHeight) {
        if (y + requiredHeight > bottom - 30 && y > top) {
            startNewPage();
        }
    };
    // Draw every wrapped line independently so a single very long field can
    // continue on subsequent pages instead of extending beyond the page.
    const auto drawPagedText = [&](const QString &text, const QFont &font,
                                   qreal x, qreal textWidth, qreal lineGap,
                                   bool repeatItemsHeader = false) {
        QTextLayout layout(text, font);
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        layout.setTextOption(option);
        QVector<QTextLine> lines;
        layout.beginLayout();
        qreal layoutY = 0;
        while (true) {
            QTextLine line = layout.createLine();
            if (!line.isValid()) break;
            line.setLineWidth(textWidth);
            line.setPosition(QPointF(0, layoutY));
            layoutY += line.height();
            lines.append(line);
        }
        layout.endLayout();
        painter.setFont(font);
        for (const QTextLine &line : lines) {
            const qreal lineHeight = qMax<qreal>(line.height(), 1);
            const int previousPage = pageNumber;
            ensureSpace(lineHeight + lineGap);
            if (repeatItemsHeader && pageNumber != previousPage) {
                painter.setFont(sectionFont);
                painter.setPen(navy);
                painter.drawText(QRectF(left, y, width, 24),
                                 Qt::AlignLeft | Qt::AlignVCenter,
                                 QStringLiteral("Descrição"));
                y += 26;
                painter.setPen(accent);
                painter.drawLine(QPointF(left, y), QPointF(right, y));
                y += 8;
                painter.setPen(navy);
            }
            line.draw(&painter, QPointF(x, y));
            y += lineHeight + lineGap;
        }
    };
    const QFontMetricsF bodyMetrics(bodyFont);
    const QFontMetricsF sectionMetrics(sectionFont);

    const QJsonObject content = snapshot.content;
    const QJsonArray items = content.value(QStringLiteral("items")).toArray();
    if (!items.isEmpty()) {
        painter.setFont(sectionFont);
        painter.setPen(navy);
        painter.drawText(QRectF(left, y, width, 24), Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("Descrição"));
        y += 26;
        painter.setPen(accent);
        painter.drawLine(QPointF(left, y), QPointF(right, y));
        y += 8;
        painter.setPen(navy);
        painter.setFont(bodyFont);
        for (const QJsonValue &value : items) {
            const QJsonObject item = value.toObject();
            const QString description = item.value(QStringLiteral("description")).toString(
                item.value(QStringLiteral("name")).toString());
            const QString quantity = jsonDisplayValue(item.value(QStringLiteral("quantity")));
            const QString unitPrice = jsonDisplayValue(item.value(QStringLiteral("unit_price")));
            const QString total = jsonDisplayValue(item.value(QStringLiteral("total")));
            QStringList lineParts;
            if (!description.isEmpty()) lineParts.append(description);
            if (!quantity.isEmpty()) lineParts.append(quantity);
            if (!unitPrice.isEmpty()) lineParts.append(unitPrice);
            if (!total.isEmpty()) lineParts.append(total);
            const QString line = lineParts.join(QStringLiteral("    "));
            painter.setPen(navy);
            drawPagedText(line, bodyFont, left, width, 4, true);
        }
    }

    painter.setPen(navy);
    for (auto it = content.begin(); it != content.end(); ++it) {
        if (it.key() == QLatin1String("items")) continue;
        const QString label = it.key().replace(QLatin1Char('_'), QLatin1Char(' '));
        const QString value = jsonDisplayValue(it.value());
        if (value.isEmpty()) continue;
        const qreal rowStart = y;
        painter.setPen(navy);
        drawPagedText(label, sectionFont, left, width * 0.32, 3);
        const qreal labelEnd = y;
        y = rowStart;
        drawPagedText(value, bodyFont, left + width * 0.34, width * 0.66, 3);
        y = qMax(y, labelEnd) + 2;
    }

    paintPageFooter();
    painter.end();
    return true;
}

} // namespace electrocad
