#! /usr/bin/env python

import os

import custom_parser
import project

REPO = project.get_repo_base()
BENCHMARKS_DIR = os.environ["DOWNWARD_BENCHMARKS"]
SCP_LOGIN = "scheur0004@login12.scicore.unibas.ch" #"myname@myserver.com"
#REMOTE_REPOS_DIR = os.environ["DOWNWARD_REPO"]

# If REVISION_CACHE is None, the default "./data/revision-cache/" is used.
REVISION_CACHE = os.environ.get("DOWNWARD_REVISION_CACHE")
if project.REMOTE:
    SUITE = project.SUITE_OPTIMAL_STRIPS
    ENV = project.BaselSlurmEnvironment(
        partition="infai_2",
        email="enya.scheurer@stud.unibas.ch",
        export=["PATH"]) #my.name@myhost.ch"
else:
    SUITE = ["blocks:probBLOCKS-4-0.pddl", "airport:p01-airport1-p1.pddl", "airport:p12-airport3-p2.pddl", "gripper:prob01.pddl"]
    ENV = project.LocalEnvironment(processes=2)

CONFIGS = [
    ("action_og", ["--search", "astar(landmark_cost_partitioning(lm_cut()))"]),
    ("action_saturated", ["--search", "astar(landmark_cost_partitioning(lm_cut(), cost_partitioning=saturated))"]),
    ("action_pcf", ["--search", "astar(landmark_cost_partitioning(lm_cut(pcfs=[pcf_hmax(), pcf_hadd(), pcf_random()])))"]),
    ("action_saturated_pcf", ["--search", "astar(landmark_cost_partitioning(lm_cut(pcfs=[pcf_hmax(), pcf_hadd(), pcf_random()]), cost_partitioning=saturated))"]),
    ("action_saturated_pcf_3random", ["--search", "astar(landmark_cost_partitioning(lm_cut(pcfs=[pcf_hmax(), pcf_hadd(), pcf_random(), pcf_random(random_seed=12), pcf_random(random_seed=24), pcf_random(random_seed=400)]), cost_partitioning=saturated))"])
]
BUILD_OPTIONS = []
DRIVER_OPTIONS = ["--overall-time-limit", "5m"]

REV_NICKS = [
    ("saturated", ""),
]
ATTRIBUTES = [
    "error",
    "total_time",
    "coverage",
    "expansions",
    "memory",
    "dead_ends",
    "evaluations",
    "generated",
    "reopened",
    "search_time",
    "run_dir",
    "initial_h_value",
    "cost",
    "expansion_until_last_jump",
    "planner_memory",
    "planner_time",
    "quality",
    "score_evaluations",
    "score_expansions",
    "score_generated",
    "score_reopened",
    "score_total_time",
    "expansions_until_last_jump",
    "landmark_amount",
    "landmark_generation_time",
    "landmark_graph_generation_time",
    "duplicates_detected",
    project.EVALUATIONS_PER_TIME,
]

exp = project.FastDownwardExperiment(environment=ENV, revision_cache=REVISION_CACHE)
for config_nick, config in CONFIGS:
    for rev, rev_nick in REV_NICKS:
        algo_name = f"{rev_nick}:{config_nick}" if rev_nick else config_nick
        exp.add_algorithm(
            algo_name,
            REPO,
            rev,
            config,
            build_options=BUILD_OPTIONS,
            driver_options=DRIVER_OPTIONS,
        )
exp.add_suite(BENCHMARKS_DIR, SUITE)

exp.add_parser(exp.EXITCODE_PARSER)
exp.add_parser(exp.TRANSLATOR_PARSER)
exp.add_parser(exp.SINGLE_SEARCH_PARSER)
exp.add_parser(custom_parser.get_parser())
exp.add_parser(exp.PLANNER_PARSER)

exp.add_step("build", exp.build)
exp.add_step("start", exp.start_runs)
exp.add_step("parse", exp.parse)
exp.add_fetcher(name="fetch")

project.add_absolute_report(
    exp, attributes=ATTRIBUTES, filter=[project.add_evaluations_per_time]
)

# The following block of code was made by AI. It solves a macOS-specific problem and removes the memory limit for local usage.
def strip_memory_limit(opts):
    result, skip = [], False
    for opt in opts:
        if skip:
            skip = False
        elif opt == "--overall-memory-limit":
            skip = True
        else:
            result.append(opt)
    return result
if not project.REMOTE:
    for algo in exp._algorithms.values():
        algo.driver_options = strip_memory_limit(algo.driver_options)



# if not project.REMOTE:
# project.add_scp_step(exp, SCP_LOGIN, REMOTE_REPOS_DIR)

attributes = ["expansions"]
pairs = [
    ("action_og", "action_saturated", "action_pcf", "action_saturated_pcf", "action_saturated_pcf_3random"),
]
suffix = "-rel" if project.RELATIVE else ""
for algo1, algo2, algo3, algo4, algo5 in pairs:
    for attr in attributes:
        exp.add_report(
            project.ScatterPlotReport(
                relative=project.RELATIVE,
                get_category=None if project.TEX else lambda run1, run2: run1["domain"],
                attributes=[attr],
                filter_algorithm=[algo1, algo2, algo3, algo4, algo5],
                filter=[project.add_evaluations_per_time],
                format="tex" if project.TEX else "png",
            ),
            name=f"{exp.name}-{algo1}-vs-{algo2}-{attr}{suffix}",
        )

project.add_compress_exp_dir_step(exp)

exp.run_steps()
