import logging
import re

from lab.parser import Parser

# for counting landmarks

class CommonParser(Parser):
    def add_repeated_pattern(
        self, name, regex, file="run.log", required=False, type=int
    ):
        def find_all_occurences(content, props):
            matches = re.findall(regex, content)
            if required and not matches:
                logging.error(f"Pattern {regex} not found in file {file}")
            props[name] = [type(m) for m in matches]

        self.add_function(find_all_occurences, file=file)

    def add_bottom_up_pattern(
        self, name, regex, file="run.log", required=False, type=int
    ):
        def search_from_bottom(content, props):
            reversed_content = "\n".join(reversed(content.splitlines()))
            match = re.search(regex, reversed_content)
            if required and not match:
                logging.error(f"Pattern {regex} not found in file {file}")
            if match:
                props[name] = type(match.group(1))

        self.add_function(search_from_bottom, file=file)

    def add_count_pattern(self, name, regex, file="run.log", required=False, type=int):
        def count_occurences(content, props):
            props[name] = len(re.findall(regex, content))
        self.add_function(count_occurences, file=file)

def get_parser():
    parser = CommonParser()
    parser.add_bottom_up_pattern(
        "search_start_time",
        r"\[t=(.+)s, \d+ KB\] g=0, 1 evaluated, 0 expanded",
        type=float,
    )
    parser.add_bottom_up_pattern(
        "search_start_memory",
        r"\[t=.+s, (\d+) KB\] g=0, 1 evaluated, 0 expanded",
        type=int,
    )
    parser.add_pattern(
        "initial_h_value",
        r"f = (\d+) \[1 evaluated, 0 expanded, t=.+s, \d+ KB\]",
        type=int,
    )
    parser.add_repeated_pattern(
        "h_values",
        r"New best heuristic value for .+: (\d+)\n",
        type=int,
    )
    parser.add_bottom_up_pattern(
        "landmark_amount",
        r"Discovered (\d+) landmarks, of which \d+ are disjunctive and \d+ are conjunctive and \d+ are action\.",
        type=int,
    )
    parser.add_bottom_up_pattern(
        "landmark_generation_time",
        r"Landmarks generation time: (\d+\.\d+)s",
        type=float,
    )
    parser.add_bottom_up_pattern(
        "landmark_graph_generation_time",
        r"Landmark graph generation time: (\d+\.\d+)s",
        type=float,
    )
    parser.add_count_pattern(
        "duplicates_detected",
        r"Duplicate Landmark detected\.",
        type=int,
    )
    return parser
