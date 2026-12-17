//
// Created by Enya Scheurer on 01/11/2026.
//
#include "landmark_factory_lm_cut.h"
#include "../heuristics/lm_cut_landmarks.h"
#include "../task_proxy.h"
#include "../plugins/plugin.h"
#include "../heuristics/lm_cut_pcf.h"
#include "../heuristics/lm_cut_heuristic.h"

using namespace std;

namespace landmarks {
    LandmarkFactoryLMCut::LandmarkFactoryLMCut(
        const std::shared_ptr<AbstractTask> &task,
        const vector<shared_ptr<PreconditionChoiceFunction>> &pcfs,
        utils::Verbosity verbosity)
    : LandmarkFactory(task, verbosity),
        pcfs(pcfs){
}

bool LandmarkFactoryLMCut::generate_lm_cut_landmarks(const shared_ptr<AbstractTask> &task, const shared_ptr<PreconditionChoiceFunction> &pcf) const {
        PCFStrategy strategy = pcf->get_pcf_strategy();
        unsigned int seed = pcf->get_seed();
        LandmarkCutLandmarks lm_cut(task, true, true, strategy, seed);

        State state = task_proxy.get_initial_state();
        vector<vector<int>> landmarkSet;
        bool success = true; // to capture if generation was unsuccessful
        lm_cut.compute_landmarks(
            state, nullptr,
            [&landmarkSet, &success](const vector<int> &lm, int) {
                if (ranges::find(lm, -1) != lm.end()) { // the syntax of this line was made with the help of AI
                    success = false;
                    return;
                }
                landmarkSet.push_back(lm);
            });
        //The landmark_callback Lambda was constructed with the help of AI. TODO: propper declaration
        for (const vector<int> &L : landmarkSet) { //for each
            Landmark l({}, DISJUNCTIVE_ACTION);
            unordered_set<int> achievers(L.begin(), L.end()); // The syntax on how to convert landmarks to an unordered_set was made with the help of AI.
            if (is_duplicate(achievers)) { // duplicate detection
                log << "Duplicate Landmark detected." << endl;
                continue;
            }
            l.possible_achievers.insert(L.begin(), L.end());
            l.first_achievers.insert(L.begin(), L.end());
            landmark_graph->add_landmark(move(l));
        }
        return success;
    }

    void LandmarkFactoryLMCut::generate_landmarks(const std::shared_ptr<AbstractTask> &task) {
        for (const auto & pcf : pcfs) {
            if (log.is_at_least_normal()) {
                log << "Generating landmarks in the initial state with LM-Cut using PCF " << pcf->get_pcf_strategy() << "."
                    << endl;
            }
            if (!generate_lm_cut_landmarks(task, pcf) && pcf->get_pcf_strategy() == PCFStrategy::RANDOM){ // only one retry
                log << "LM generation retry for RANDOM." << endl;
                pcf->set_seed(pcf->get_seed()+1);
                bool success = generate_lm_cut_landmarks(task, pcf);
                log << "LM retry was success" << boolalpha << success << "." << endl;
            }
        }
        achievers_calculated = true;
        landmark_graph->set_landmark_ids();
    }


    bool LandmarkFactoryLMCut::is_duplicate(const unordered_set<int> &achievers) const {
        for (auto &node : *landmark_graph) {
            Landmark existing = node->get_landmark();
            if (existing.type == DISJUNCTIVE_ACTION && achievers == existing.possible_achievers) {
                return true;
            }
        } return false;
    }


    bool LandmarkFactoryLMCut::supports_conditional_effects() const {
        return false;
    }

    class LandmarkFactoryLMCutFeature
        : public plugins::TypedFeature<TaskIndependentLandmarkFactory> {
    public:
        LandmarkFactoryLMCutFeature() : TypedFeature("lm_cut") {
            add_landmark_factory_options_to_feature(*this);
            add_list_option<shared_ptr<TaskIndependentPreconditionChoiceFunction>>(
                "pcfs", "precondition choice functions", "[pcf_hmax()]");
        }

    virtual std::shared_ptr<TaskIndependentLandmarkFactory> create_component(
        const plugins::Options &opts) const override {
        return components::make_auto_task_independent_component<
            LandmarkFactoryLMCut, LandmarkFactory>(
            opts.get_list<shared_ptr<TaskIndependentPreconditionChoiceFunction>>(
                "pcfs"),
            get_landmark_factory_arguments_from_options(opts));
        }
    };
    static plugins::FeaturePlugin<LandmarkFactoryLMCutFeature> _plugin;
}


