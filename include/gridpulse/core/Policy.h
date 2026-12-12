#pragma once
namespace gp {
enum class Fairness { Equal, Proportional };

// Configurable shedding / allocation policy.
struct Policy {
    double   maxGenLoadFraction = 1.0;   // 0.9 = keep 10% spinning reserve
    Fairness fairness           = Fairness::Equal;
    double   allocQuantumMW     = 0.25;  // chunk size of the fair round-robin allocator
    bool     protectionOn       = true;
    double   warnFraction       = 0.8;   // flow > 80% of capacity -> orange warning
    double   n1MinTier2Pct      = 80.0;  // N-1 pass rule: Tier-1 100% and Tier-2 >= this
};
}
