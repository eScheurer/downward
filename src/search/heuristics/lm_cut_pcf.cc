// This file was created by Aenas...
// TODO: Proper declaration
#include "lm_cut_pcf.h"
#include "lm_cut_landmarks.h"

#include "../utils/logging.h"
#include "../utils/system.h"
#include "../plugins/plugin.h"

using namespace std;
namespace lm_cut_heuristic {
PreconditionChoiceFunction::PreconditionChoiceFunction(
    const shared_ptr<AbstractTask> &task, const PCFStrategy &pcf_strategy,
    unsigned int seed)
    : TaskSpecificComponent(task), pcf_strategy(pcf_strategy), seed(seed) {
    utils::g_log << "PCF Strategy: " << pcf_strategy << endl;
    utils::g_log << "PCF Seed: " << seed << endl;
}

std::unique_ptr<LandmarkCutHeuristicExploration> PreconditionChoiceFunction::get_heuristic_exploration(LandmarkCutCore &core) {
    if (pcf_strategy == PCFStrategy::HMAX) {
        return std::make_unique<LandmarkCutHMaxExploration>(core);
    } else if (pcf_strategy == PCFStrategy::HADD) {
        return std::make_unique<LandmarkCutHAddExploration>(core);
    } else if (pcf_strategy == PCFStrategy::RANDOM) {
        return std::make_unique<LandmarkCutTotallyRandomExploration>(core, seed);
    } else if (pcf_strategy == PCFStrategy::ALMOST_RANDOM) {
        return std::make_unique<LandmarkCutAlmostRandomExploration>(core, seed);
    } else {
        throw std::runtime_error("Unsupported PCF strategy");
    }
}

ostream &operator<<(ostream &os, const PCFStrategy &pcf) {
    switch (pcf) {
    case PCFStrategy::HMAX:
        return os << "hmax";
    case PCFStrategy::HADD:
        return os << "hadd";
    case PCFStrategy::RANDOM:
        return os << "random";
    case PCFStrategy::ALMOST_RANDOM:
        return os << "almost_random";
    default:
        cerr << "Name of PCFStrategy not known";
        utils::exit_with(utils::ExitCode::SEARCH_UNSUPPORTED);
    }
}

static plugins::TypedEnumPlugin<PCFStrategy> _mutex_type_enum_plugin({
        {"hmax", "pcf using hmax"},
        {"hadd", "pcf using hadd"},
        {"random", "pcf using random selection"},
        {"almost_random", "pcf using random selection avoiding preconditions already in the GOAL_ZONE"}
    });

static class PCFCategoryPlugin
    : public plugins::TypedCategoryPlugin<
          TaskIndependentPreconditionChoiceFunction> {
public:
    PCFCategoryPlugin() : TypedCategoryPlugin("PreconditionChoiceFunction") {
        document_synopsis("TODO");
    }
} _category_plugin;

class PCFHMaxFeature
    : public plugins::TypedFeature<TaskIndependentPreconditionChoiceFunction> {
public:
    PCFHMaxFeature() : TypedFeature("pcf_hmax") {
    }

    virtual std::shared_ptr<TaskIndependentPreconditionChoiceFunction>
    create_component(const plugins::Options & /*opts*/) const override {
        return components::make_auto_task_independent_component<
            PreconditionChoiceFunction, PreconditionChoiceFunction>(
            PCFStrategy::HMAX, 0);
    }
};
static plugins::FeaturePlugin<PCFHMaxFeature> _plugin_hmax;

class PCFHAddFeature
    : public plugins::TypedFeature<TaskIndependentPreconditionChoiceFunction> {
public:
    PCFHAddFeature() : TypedFeature("pcf_hadd") {
    }

    virtual std::shared_ptr<TaskIndependentPreconditionChoiceFunction>
    create_component(const plugins::Options & /*opts*/) const override {
        return components::make_auto_task_independent_component<
            PreconditionChoiceFunction, PreconditionChoiceFunction>(
            PCFStrategy::HADD, 0);
    }
};
static plugins::FeaturePlugin<PCFHAddFeature> _plugin_hadd;

class PCFRandomFeature
    : public plugins::TypedFeature<TaskIndependentPreconditionChoiceFunction> {
public:
    PCFRandomFeature() : TypedFeature("pcf_random") {
         utils::add_rng_options_to_feature(*this);
    }

    virtual std::shared_ptr<TaskIndependentPreconditionChoiceFunction>
    create_component(const plugins::Options &opts) const override {
        auto [random_seed] = utils::get_rng_arguments_from_options(opts);
        return components::make_auto_task_independent_component<
            PreconditionChoiceFunction, PreconditionChoiceFunction>(
            PCFStrategy::RANDOM, random_seed);
    }
};
static plugins::FeaturePlugin<PCFRandomFeature> _plugin_random;

class PCFAlmostRandomFeature
    : public plugins::TypedFeature<TaskIndependentPreconditionChoiceFunction> {
public:
    PCFAlmostRandomFeature() : TypedFeature("pcf_almost_random") {
        utils::add_rng_options_to_feature(*this);
    }

    virtual std::shared_ptr<TaskIndependentPreconditionChoiceFunction>
    create_component(const plugins::Options &opts) const override {
        auto [random_seed] = utils::get_rng_arguments_from_options(opts);
        return components::make_auto_task_independent_component<
            PreconditionChoiceFunction, PreconditionChoiceFunction>(
            PCFStrategy::ALMOST_RANDOM, random_seed);
    }
};
static plugins::FeaturePlugin<PCFAlmostRandomFeature> _plugin_almost_random;
}
