//
// Created by Enya Scheurer on 01/11/2026.
//

#ifndef LANDMARK_FACTORY_LM_CUT_H
#define LANDMARK_FACTORY_LM_CUT_H

#include "landmark_factory.h"
#include <unordered_set>

#include "../heuristics/lm_cut_heuristic.h"
#include "../heuristics/lm_cut_pcf.h"

using namespace lm_cut_heuristic;
namespace landmarks {


class LandmarkFactoryLMCut : public LandmarkFactory {
    void generate_lm_cut_landmarks(
        const std::shared_ptr<AbstractTask> &task,
        const std::shared_ptr<PreconditionChoiceFunction> &pcf) const;
    void generate_landmarks(
        const std::shared_ptr<AbstractTask> &task) override;

    bool is_duplicate(const std::unordered_set<int> &achievers) const;

    std::unordered_set<int> first_achievers;
    std::unordered_set<int> possible_achievers;
    std::vector<std::shared_ptr<PreconditionChoiceFunction>> pcfs;

public:
    LandmarkFactoryLMCut(
        const std::shared_ptr<AbstractTask> &task,
        const std::vector<std::shared_ptr<PreconditionChoiceFunction>> &pcfs,
        utils::Verbosity verbosity);

    virtual bool supports_conditional_effects() const override;
};
}
#endif //LANDMARK_FACTORY_LM_CUT_H

