#include <algorithm>
#include <cctype>
#include <string>

#include "disksim/core/Policies.hpp"

namespace disksim {

namespace {

// "C-LOOK", "c_look", "clook" -> "CLOOK"
std::string normalize(const std::string& name) {
    std::string key;
    for (const char ch : name) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            key += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
    }
    return key;
}

}  // namespace

std::vector<PolicyPtr> makeAllPolicies() {
    std::vector<PolicyPtr> policies;
    policies.push_back(std::make_unique<FcfsPolicy>());
    policies.push_back(std::make_unique<SstfPolicy>());
    policies.push_back(std::make_unique<ScanPolicy>());
    policies.push_back(std::make_unique<CScanPolicy>());
    policies.push_back(std::make_unique<LookPolicy>());
    policies.push_back(std::make_unique<CLookPolicy>());
    return policies;
}

const std::vector<std::string>& policyNames() {
    static const std::vector<std::string> names = [] {
        std::vector<std::string> result;
        for (const PolicyPtr& policy : makeAllPolicies()) result.push_back(policy->name());
        return result;
    }();
    return names;
}

PolicyPtr makePolicy(const std::string& name) {
    const std::string wanted = normalize(name);
    for (PolicyPtr& policy : makeAllPolicies()) {
        if (normalize(policy->name()) == wanted) return std::move(policy);
    }
    return nullptr;
}

}  // namespace disksim
