// This file was created by Aenas...
// TODO: Proper declaration

#ifndef HEURISTICS_LM_CUT_PCF_H
#define HEURISTICS_LM_CUT_PCF_H

#include "../component.h"

#include <iostream>
#include <memory>
#include <random>

namespace lm_cut_heuristic {
class LandmarkCutCore;
class LandmarkCutHeuristicExploration;

enum class PCFStrategy {
    HMAX,
    HADD,
    RANDOM,
    ALMOST_RANDOM
};

class PreconditionChoiceFunction : public components::TaskSpecificComponent {
protected:
    PCFStrategy pcf_strategy;
    unsigned int seed;
public:
    std::unique_ptr<LandmarkCutHeuristicExploration> get_heuristic_exploration(LandmarkCutCore &core);
    PreconditionChoiceFunction(
        const std::shared_ptr<AbstractTask> &task,
        const PCFStrategy &pcf_strategy, unsigned int seed);

    PCFStrategy get_pcf_strategy() const { return pcf_strategy; }
    unsigned int get_seed() const { return seed; }
    void set_seed(unsigned int newSeed) {
        seed = newSeed;
    }
};
using TaskIndependentPreconditionChoiceFunction =
    components::TaskIndependentComponent<PreconditionChoiceFunction>;

std::ostream &operator<<(std::ostream &os, const PCFStrategy &pcf_strategy);
}

#endif
