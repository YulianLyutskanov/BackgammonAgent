# Shows how a training of Beta Yuli is going, while it runs. It only reads the file, so it can be closed and opened
# again at any time. Needs only Python itself:
#     python ml/watch_training.py results/genetic/beta_depth2_seed1/population.csv
import os
import sys
import time
from math import sqrt
from statistics import mean, pstdev

# The settings of betaGeneticAlgorithm.cpp
GENERATIONS = 40
POPULATION_SIZE = 80
ELITE_COUNT = 10
FIRST_CHANCE, LAST_CHANCE = 1, 1 / 8
FIRST_STEP, LAST_STEP = 2, 0.1
FINAL_TIME = 4  # the final takes about as long as 4 generations: fewer games, but with the full search

BETA_WEIGHTS = [-0.25, 2, 6, 5, -3, -1 / 6, -1, 1]
NAMES = ["x2 риск", "x3 навън", "x4 дом", "x5 стена", "x6 удар", "x7 загуба", "x8 извън", "x9 заети"]
BARS = "▁▂▃▄▅▆▇█"
GREEN, RED, BOLD, DIM, END = "\033[92m", "\033[91m", "\033[1m", "\033[2m", "\033[0m"


class Individual:
	def __init__(self, values):
		self.win_rate = float(values[0])
		self.games = int(values[1])
		self.weights = tuple(float(value) for value in values[3:])  # values[2] is x1, always -1

	# How far luck can move this win rate. More games = less luck.
	def luck(self):
		return 0.98 / sqrt(self.games)

	def surely_at_least(self):
		return self.win_rate - self.luck()


# Returns the first line, the finished generations (lists of individuals, best first) and the finalists.
def read(path):
	with open(path, encoding="utf-8") as file:
		lines = [line.strip() for line in file if line.endswith("\n")]
	generations, finalists = {}, []
	for line in lines[2:]:
		first, *values = line.split(",")
		if first == "# finalist":
			finalists.append(Individual(values))
		else:
			generations.setdefault(int(first), []).append(Individual(values))
	return lines[0], [g for g in generations.values() if len(g) == POPULATION_SIZE], finalists


# The elites were chosen because they won a lot, so their own win rate is partly luck. This is how the same individuals
# did in the next generation, with new dice.
def retest(before, now):
	new_games = min(individual.games for individual in now)
	old = {(individual.weights, individual.games): individual for individual in before[:ELITE_COUNT]}
	wins = games = 0
	for individual in now:
		elite = old.get((individual.weights, individual.games - new_games))
		if elite:
			wins += individual.win_rate * individual.games - elite.win_rate * elite.games
			games += new_games
	return wins / games if games else None


# How different the individuals are: the spread of every weight, compared with the weight of Beta.
def diversity(individuals):
	columns = zip(*(individual.weights for individual in individuals))
	return mean(pstdev(column) / abs(beta) for column, beta in zip(columns, BETA_WEIGHTS))


def percent(value):
	if value is None:
		return "  -  "
	color = GREEN if value > 0.5 else RED
	return f"{color}{100 * value:4.1f}%{END}"


def clock(seconds):
	minutes = int(seconds / 60)
	return f"{minutes // 60}:{minutes % 60:02} ч"


def graph(values):
	low, high = min(values), max(values)
	return "".join(BARS[int((value - low) / (high - low + 1e-9) * 7.99)] for value in values)


def fade(first, last, generation):
	return first + (last - first) * (generation - 1) / (GENERATIONS - 1)


def show_time(path, done, is_over):
	start, last = os.path.getctime(path), os.path.getmtime(path)
	filled = 40 * done // GENERATIONS
	print(f"Поколение {BOLD}{done} от {GENERATIONS}{END}  [{'█' * filled}{'░' * (40 - filled)}] {100 * done // GENERATIONS}%")
	if is_over:
		print(f"Продължи {clock(last - start)}")
		return
	if done == 0:
		print(f"Първото поколение още се играе, минали са {clock(time.time() - start)}")
		return
	one = (last - start) / done
	end = start + one * (GENERATIONS + FINAL_TIME)
	print(f"Минаха {clock(time.time() - start)}, остават около {clock(max(0, end - time.time()))}, "
		f"край към {time.strftime('%H:%M', time.localtime(end))}. Едно поколение: {one / 60:.1f} мин.")
	waiting = time.time() - last
	if done == GENERATIONS:
		print("Финал: най-добрите 3 играят по 20 000 нови партии с пълно търсене")
	elif waiting > 3 * one:
		print(f"{RED}Няма ново поколение от {waiting / 60:.0f} мин. Провери дали обучението още върви.{END}")
	else:
		print(f"{DIM}Следващото поколение: около {min(99, 100 * waiting / one):.0f}% готово{END}")


def show_strength(generations):
	now = generations[-1]
	surest = max(now, key=Individual.surely_at_least)
	print(f"\n{BOLD}Печелят ли срещу сегашната Beta?{END} (над 50% = по-силни)")
	averages = [mean(individual.win_rate for individual in g) for g in generations]
	print(f"  Всички {POPULATION_SIZE} средно             {percent(averages[-1])}   {graph(averages)}")
	retests = [retest(before, after) for before, after in zip(generations, generations[1:])]
	if retests:
		print(f"  Елитът с нови зарове        {percent(retests[-1])}   {' ' + graph(retests)}   {DIM}най-честното число{END}")
	print(f"  Най-сигурният индивид       {percent(surest.win_rate)}   от {surest.games} партии, "
		f"без късмета поне {percent(surest.surely_at_least())}")


def show_search(generations):
	now, done = generations[-1], len(generations)
	fewest = min(individual.games for individual in now)
	new_elites = sum(individual.games == fewest for individual in now[:ELITE_COUNT])
	print(f"\n{BOLD}Търсенето{END}")
	print(f"  Разнообразие    {100 * diversity(now) / diversity(generations[0]):3.0f}% от началното   "
		f"{graph([diversity(g) for g in generations])}")
	print(f"  Нови в елита    {new_elites} от {ELITE_COUNT}")
	print(f"  Мутация         всеки ген с шанс {100 * fade(FIRST_CHANCE, LAST_CHANCE, done):.0f}%, "
		f"до ±{fade(FIRST_STEP, LAST_STEP, done):.2f} пъти теглото на Beta")


def show_weights(title, weights):
	print(f"  {title:18}" + "".join(f"{weight:10.2f}" for weight in weights))


def show_all_weights(generations, surest):
	elites = list(zip(*(individual.weights for individual in generations[-1][:ELITE_COUNT])))
	print(f"\n{BOLD}Теглата{END}\n" + " " * 20 + "".join(f"{name:>10}" for name in NAMES))
	show_weights("сегашна Beta", BETA_WEIGHTS)
	show_weights("елит, средно", [mean(column) for column in elites])
	show_weights("елит, най-малко", [min(column) for column in elites])
	show_weights("елит, най-много", [max(column) for column in elites])
	show_weights("най-сигурният", surest.weights)


def show_history(generations):
	print(f"\n{BOLD}Последните поколения{END}")
	print("   №   всички   елит с нови зарове   най-сигурен, поне   разнообразие")
	for i in range(max(0, len(generations) - 10), len(generations)):
		g = generations[i]
		again = retest(generations[i - 1], g) if i > 0 else None
		print(f"  {i + 1:2}    {percent(mean(individual.win_rate for individual in g))}         {percent(again)}"
			f"                {percent(max(individual.surely_at_least() for individual in g))}"
			f"              {100 * diversity(g) / diversity(generations[0]):3.0f}%")


def show_finalists(finalists):
	print(f"\n{BOLD}ОБУЧЕНИЕТО СВЪРШИ. Финалистите срещу сегашната Beta, с нови зарове:{END}")
	for finalist in finalists:
		show_weights(f"{100 * finalist.win_rate:.2f}%", finalist.weights)
	luck = finalists[0].luck()
	answer = "да, повече от късмета" if finalists[0].win_rate - luck > 0.5 else "не е сигурно"
	print(f"  Късметът стига до ±{100 * luck:.1f}%. По-силен ли е победителят от Beta: {BOLD}{answer}{END}")


def show(path):
	title, generations, finalists = read(path)
	print("\033[H\033[J" + f"{BOLD}Обучение на Beta Yuli{END}   {DIM}{title}{END}\n")
	show_time(path, len(generations), bool(finalists))
	if generations:
		show_strength(generations)
		show_search(generations)
		show_all_weights(generations, max(generations[-1], key=Individual.surely_at_least))
		show_history(generations)
	if finalists:
		show_finalists(finalists)
	return bool(finalists)


os.system("")  # turns on the colors in the Windows console
while not show(sys.argv[1]):
	time.sleep(5)
