/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "documentsnapshot.h"

#include <QString>

namespace electrocad {

// Renders an issued snapshot directly to a searchable, vector-based PDF.
class DocumentPdfExporter
{
public:
    bool exportSnapshot(const DocumentSnapshot &snapshot,
                        const QString &filePath,
                        QString *error = nullptr) const;
};

} // namespace electrocad
