#pragma once

#include "core/DataImportService.h"

#include <QString>
#include <QUrl>

namespace craftflow {

struct ApiSyncResult {
    ImportResult imported;
    QString message;
    bool simulated = false;
};

class ApiInquiryService {
public:
    static ApiSyncResult fetchInquiries(const QUrl& url,
                                        const QString& token,
                                        CraftFlowService& service);
    static ApiSyncResult simulateInquiry(CraftFlowService& service);
};

} // namespace craftflow

