#include "landmark_cost_partitioning_heuristic.h"

#include "landmark_cost_partitioning_algorithms.h"
#include "landmark_factory.h"
#include "landmark_status_manager.h"

#include "../cost_saturation/greedy_order_utils.h"
#include "../plugins/plugin.h"
#include "../task_utils/successor_generator.h"
#include "../task_utils/task_properties.h"
#include "../utils/markup.h"
#include "../utils/rng_options.h"

#include <cmath>
#include <limits>

// TODO: The implementation for saturated cost partitioning is copied/base on the Scorpion Planer, declaration

using namespace std;

namespace landmarks {
LandmarkCostPartitioningHeuristic::LandmarkCostPartitioningHeuristic(
    const shared_ptr<AbstractTask> &task,
    const shared_ptr<LandmarkFactory> &lm_factory, bool pref, bool prog_goal,
    bool prog_gn, bool prog_r, bool cache_estimates, const string &description,
    utils::Verbosity verbosity, CostPartitioningMethod cost_partitioning,
    bool alm, lp::LPSolverType lpsolver,
    cost_saturation::ScoringFunction scoring_function, int random_seed)
    : LandmarkHeuristic(task, pref, cache_estimates, description, verbosity) {
    if (log.is_at_least_normal()) {
        log << "Initializing landmark cost partitioning heuristic..." << endl;
    }
    check_unsupported_features(lm_factory);
    initialize(lm_factory, prog_goal, prog_gn, prog_r);
    set_cost_partitioning_algorithm(cost_partitioning, lpsolver, alm, scoring_function, random_seed);
}

void LandmarkCostPartitioningHeuristic::check_unsupported_features(
    const shared_ptr<LandmarkFactory> &landmark_factory) {
    if (task_properties::has_axioms(task_proxy)) {
        cerr << "Cost partitioning does not support axioms." << endl;
        utils::exit_with(utils::ExitCode::SEARCH_UNSUPPORTED);
    }

    if (!landmark_factory->supports_conditional_effects() &&
        task_properties::has_conditional_effects(task_proxy)) {
        cerr << "Conditional effects not supported by the landmark "
             << "generation method." << endl;
        utils::exit_with(utils::ExitCode::SEARCH_UNSUPPORTED);
    }
}

void LandmarkCostPartitioningHeuristic::set_cost_partitioning_algorithm(
    const CostPartitioningMethod cost_partitioning, lp::LPSolverType lpsolver,
    bool use_action_landmarks,
    cost_saturation::ScoringFunction scoring_function, int random_seed) {
    vector<int> operator_costs =
        task_properties::get_operator_costs(task_proxy);
    if (cost_partitioning == CostPartitioningMethod::OPTIMAL) {
        cost_partitioning_algorithm =
            make_unique<OptimalCostPartitioningAlgorithm>(
                task_properties::get_operator_costs(task_proxy),
                *landmark_graph, lpsolver);
    } else {
        bool reuse_costs = false;
        bool greedy = false;
        if (cost_partitioning == CostPartitioningMethod::UNIFORM) {
            reuse_costs = false;
            greedy = false;
        } else if (cost_partitioning == CostPartitioningMethod::SATURATED) {
            reuse_costs = true;
            greedy = true;
        } else {
            ABORT("Unknown cost partitioning method");
        }
        shared_ptr<utils::RandomNumberGenerator> rng =
            utils::get_rng(random_seed);
        cost_partitioning_algorithm =
            make_unique<UniformCostPartitioningAlgorithm>(
                operator_costs, *landmark_graph, use_action_landmarks, reuse_costs, greedy, scoring_function, rng);
    }
}

int LandmarkCostPartitioningHeuristic::get_heuristic_value(
    const State &ancestor_state) {
    constexpr double epsilon = 0.01;

    double h_val =
        cost_partitioning_algorithm->get_cost_partitioned_heuristic_value(
            *landmark_status_manager, ancestor_state);
    if (h_val == numeric_limits<double>::max()) {
        return DEAD_END;
    } else {
        return static_cast<int>(ceil(h_val - epsilon));
    }
}

bool LandmarkCostPartitioningHeuristic::is_safe() const {
    /* Since check_unsupported_features prevents instantiating this heuristic
       on tasks where it could be unsafe, we can return true here. */
    return true;
}

class LandmarkCostPartitioningHeuristicFeature
    : public plugins::TypedFeature<TaskIndependentEvaluator> {
public:
    LandmarkCostPartitioningHeuristicFeature()
        : TypedFeature("landmark_cost_partitioning") {
        document_title("Landmark cost partitioning heuristic");
        /*
          We usually have the options of base classes behind the options
          of specific implementations. In the case of landmark
          heuristics, we decided to have the common options at the front
          because it feels more natural to specify the landmark factory
          before the more specific arguments like the used LP solver in
          the case of an optimal cost partitioning heuristic.
        */
        add_landmark_heuristic_options_to_feature(
            *this, "landmark_cost_partitioning");
        add_option<CostPartitioningMethod>(
            "cost_partitioning",
            "strategy for partitioning operator costs among landmarks",
            "uniform");
        add_option<bool>("alm", "use action landmarks", "true");
        lp::add_lp_solver_option_to_feature(*this);
        cost_saturation::add_scoring_function_to_feature(*this);
        utils::add_rng_options_to_feature(*this);

        document_note(
            "History Note",
            "Formerly known as the admissible landmark heuristic.\n"
            "The original landmark heuristic is described in the following "
            "article:" +
                utils::format_journal_reference(
                    {"Silvia Richter", "Matthias Westphal"},
                    "The LAMA Planner: Guiding Cost-Based Anytime Planning "
                    "with Landmarks",
                    "https://doi.org/10.1613/jair.2972",
                    "Journal of Artificial Intelligence Research", "39",
                    "127-177", "2010") +
                "Admissible landmark heuristics based on cost partitioning are "
                "described in the following paper:" +
                utils::format_conference_reference(
                    {"Erez Karpas", "Carmel Domshlak"},
                    "Cost-Optimal Planning with Landmarks",
                    "https://www.ijcai.org/Proceedings/09/Papers/288.pdf",
                    "Proceedings of the 21st International Joint Conference on "
                    "Artificial Intelligence (IJCAI 2009)",
                    "1728-1733", "AAAI Press", "2009"));
        document_note(
            "Usage with A*",
            "We recommend to add this heuristic as lazy_evaluator when using "
            "it in the A* algorithm. This way, the heuristic is recomputed "
            "before a state is expanded, leading to improved estimates that "
            "incorporate all knowledge gained from paths that were found after "
            "the state was inserted into the open list.");
        document_note(
            "Consistency",
            "The heuristic is consistent along single paths if it is "
            "set as lazy_evaluator; i.e. when expanding s then we have "
            "h(s) <= h(s')+cost(a) for all successors s' of s reached "
            "with a. But newly found paths to s can increase h(s), at "
            "which point the above inequality might not hold anymore.");
        document_note(
            "Optimal Cost Partitioning",
            "To use ``cost_partitioning=optimal``, you must build the "
            "planner with LP support. See "
            "[build instructions https://github.com/aibasel/downward/blob/main/BUILD.md].");
        document_note(
            "Preferred operators",
            "Preferred operators should not be used for optimal planning. See "
            "Evaluator#Landmark_sum_heuristic for more information on using "
            "preferred operators; the comments there also apply to this "
            "heuristic.");

        document_language_support("action costs", "supported");
        document_language_support(
            "conditional_effects",
            "supported if the LandmarkFactory supports them; otherwise "
            "not supported");
        document_language_support("axioms", "not allowed");

        document_property("admissible", "yes");
        document_property(
            "consistent", "no; see document note about consistency");
        document_property("safe", "yes");
    }

    virtual shared_ptr<TaskIndependentEvaluator> create_component(
        const plugins::Options &opts) const override {
        return components::make_auto_task_independent_component<
            LandmarkCostPartitioningHeuristic, Evaluator>(
            get_landmark_heuristic_arguments_from_options(opts),
            opts.get<CostPartitioningMethod>("cost_partitioning"),
            opts.get<bool>("alm"),
            lp::get_lp_solver_arguments_from_options(opts),
            opts.get<cost_saturation::ScoringFunction>("scoring_function"),
            utils::get_rng_arguments_from_options(opts));
    }
};

static plugins::FeaturePlugin<LandmarkCostPartitioningHeuristicFeature> _plugin;

static plugins::TypedEnumPlugin<CostPartitioningMethod> _enum_plugin({
    {"optimal", "use optimal (LP-based) cost partitioning"},
    {"uniform", "partition operator costs uniformly among all landmarks "
                "achieved by that operator"},
    {"saturated",
                "order landmarks and give each landmakr the costs of all the operators it contains, but reuse costs not consumed by earlier landmarks"},
});
}
