#pragma once

#include "core/CraftFlowService.h"

#include <QString>
#include <QStringList>

namespace craftflow {

struct ImportResult {
    int totalRows = 0;
    int importedRows = 0;
    int skippedRows = 0;
    QStringList errors;

    QString summary() const;
};

class DataImportService {
public:
    static ImportResult importProjects(const QString& path,
                                       const QString& sourceLabel,
                                       CraftFlowService& service);
    static ImportResult importSuppliers(const QString& path,
                                        CraftFlowService& service);
    static ImportResult importQuotes(const QString& path,
                                     CraftFlowService& service);

private:
    static QStringList parseCsvLine(const QString& line);
    static std::vector<QStringList> readCsv(const QString& path);
    static QString field(const QStringList& row, const QStringList& headers, const QString& name);
};

} // namespace craftflow

