//
// Created by Enya Scheurer on 01/11/2026.
//
#include "landmark_factory_lm_cut.h"
#include "../heuristics/lm_cut_landmarks.h"
#include "../task_proxy.h"
#include "../plugins/plugin.h"

using namespace std;

namespace landmarks {
    LandmarkFactoryLMCut::LandmarkFactoryLMCut(
        const std::shared_ptr<AbstractTask> &task,
        const vector<shared_ptr<PreconditionChoiceFunction>> &pcfs,
        utils::Verbosity verbosity)
    : LandmarkFactory(task, verbosity) {
    utils::unused_variable(pcfs);
}

void LandmarkFactoryLMCut::generate_lm_cut_landmarks(const shared_ptr<AbstractTask> &task, PCFStrategy strategy) const {
        LandmarkCutLandmarks lm_cut(task, true, true, strategy);

        State state = task_proxy.get_initial_state();
        vector<vector<int>> landmarkSet;
        // entweder um parameter erweitern oder abhängig von prcondition choice if case machen
        lm_cut.compute_landmarks(
            state, nullptr,
            [&landmarkSet](const vector<int> &lm, int) {
                if (find(lm.begin(), lm.end(), -1) != lm.end()) // the syntax of this line was made with the help of AI
                    return;
                landmarkSet.push_back(lm);
            });
        //The landmark_callback Lambda was constructed with the help of AI. TODO: propper declaration

        for (const vector<int> &L : landmarkSet) { //for each
            Landmark l({}, DISJUNCTIVE_ACTION);
            l.possible_achievers.insert(L.begin(), L.end());
            l.first_achievers.insert(L.begin(), L.end());
            landmark_graph->add_landmark(move(l));
        }
    }

    void LandmarkFactoryLMCut::generate_landmarks(const std::shared_ptr<AbstractTask> &task) {
        if (log.is_at_least_normal()) {
            log << "Generating landmarks in the initial state with LM-Cut."
                << endl;
        }
        generate_lm_cut_landmarks(task); //for h_max
        generate_lm_cut_landmarks(task, PCFStrategy::HADD); //for h_max
        log << "HADD landmarks generated!"
                 << endl;
        generate_lm_cut_landmarks(task, PCFStrategy::RANDOM); //for h_add
        log << "RANDOM landmarks generated!"
                 << endl;

        achievers_calculated = true;
        landmark_graph->set_landmark_ids();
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

