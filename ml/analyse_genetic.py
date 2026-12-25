# Summarises a run of the genetic algorithm. Needs only Python itself:
#     python ml/analyse_genetic.py results/genetic/alpha_depth2_seed1
import csv
import sys
from statistics import mean, stdev

WEIGHTS = ["w2", "w3", "w4", "w5", "w6", "w7"]


def read(path):
	with open(path) as file:
		rows = list(csv.DictReader(line for line in file if not line.startswith("#")))
	return [{name: float(value) for name, value in row.items()} for row in rows]


def column(individuals, name):
	return [individual[name] for individual in individuals]


def line(title, values):
	print(f"{title:18}" + "".join(f"{value:9.2f}" for value in values))


def header(title, names):
	print("\n" + title)
	print(" " * 18 + "".join(f"{name:>9}" for name in names))


population = read(sys.argv[1] + "/population.csv")
generations = {}
for individual in population:
	generations.setdefault(int(individual["generation"]), []).append(individual)
last = max(generations)

header("Average of 10 generations: win rate in % and weights", ["manual", "champion"] + WEIGHTS)
for first in range(1, last + 1, 10):
	group = [x for x in population if first <= x["generation"] < first + 10]
	rates = [100 * mean(column(group, name)) for name in ("against_manual", "against_champion")]
	line(f"{first}-{first + 9}", rates + [mean(column(group, name)) for name in WEIGHTS])

header("How different the individuals are (standard deviation)", WEIGHTS)
for generation in (1, last // 2, last):
	line(f"generation {generation}", [stdev(column(generations[generation], name)) for name in WEIGHTS])

header(f"Weights in generation {last}", WEIGHTS)
for title, function in (("smallest", min), ("average", mean), ("biggest", max)):
	line(title, [function(column(generations[last], name)) for name in WEIGHTS])

# Everyone in a generation shares the luck of its dice, so the individuals are compared with their own generation.
for individual in population:
	average = mean(column(generations[int(individual["generation"])], "fitness"))
	individual["above"] = 100 * (individual["fitness"] - average)
best = sorted((x for x in population if x["generation"] > last - 10), key=lambda x: -x["above"])[:10]
header("Best of the last 10 generations: % above the average of their generation", ["above"] + WEIGHTS)
for individual in best:
	line(f"generation {individual['generation']:.0f}", column([individual], "above") + [individual[name] for name in WEIGHTS])
