#pragma once

#include "core/CraftFlowService.h"

namespace craftflow {

struct SimulationReport {
    QString batchId;
    QString primaryProjectId;
    int newInquiries = 0;
    int analyzedInquiries = 0;
    int confirmedProjects = 0;
    int quotations = 0;
    int tasks = 0;
    int activities = 0;
    int replacedProjects = 0;
    QDate simulatedDate;
};

class SimulationService {
public:
    static SimulationReport runOneMonth(CraftFlowService& service);
};

} // namespace craftflow

