#include "disksim/core/ScheduleResult.hpp"

namespace disksim {

long long ScheduleResult::totalSeekDistance() const {
    long long total = 0;
    for (const HeadMove& move : moves) total += move.countedDistance();
    return total;
}

Time ScheduleResult::finishTime() const { return services.empty() ? 0 : services.back().completionTime; }

std::vector<int> ScheduleResult::serviceOrderCylinders() const {
    std::vector<int> cylinders;
    cylinders.reserve(services.size());
    for (const ServiceRecord& service : services) cylinders.push_back(service.request.cylinder);
    return cylinders;
}

}  // namespace disksim
