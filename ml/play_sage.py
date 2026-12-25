# Beta Yuli against Open Sage, one of the strongest free programs for backgammon: https://github.com/markbgsage/bgsage
#     python ml/play_sage.py <our depth> <level of Sage> <games> <first seed> <output file>
# Our C++ program rolls the dice and keeps the rules, and Sage only chooses one of the legal turns that we send it.
# Needs Python 3.10 to 3.14 with "pip install bgsage==3.4.20261222".
import shutil
import subprocess
import sys
from math import sqrt
from multiprocessing import Pool
from bgsage import BgBotAnalyzer

PROCESSES = 8
GAMES_PER_PART = 20  # an even number, because every two games have the same dice


# Returns the number of the turn that Sage prefers.
def choose(sage, question):
	die1, die2, *numbers = map(int, question.split())
	board, *legal = [numbers[i:i + 26] for i in range(0, len(numbers), 26)]
	# A match to one point: only winning counts, without gammons and without the doubling cube, exactly like our games.
	ranking = sage.checker_play(board, die1, die2, away1=1, away2=1, is_crawford=True).moves  # best first
	return next(legal.index(move.board) for move in ranking if move.board in legal)


# Plays a few games and returns how many of them Beta Yuli won.
def play_part(depth, level, first_seed):
	sage = BgBotAnalyzer(eval_level=level, parallel_threads=1)
	command = [shutil.which("build/play_outside"), depth, str(GAMES_PER_PART), str(first_seed)]
	with subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as our_program:
		for line in our_program.stdout:
			if line.startswith("won"):
				return int(line.split()[1])
			print(choose(sage, line), file=our_program.stdin, flush=True)
	raise RuntimeError("our program stopped before the end")


if __name__ == "__main__":
	depth, level, games, first_seed, path = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
	parts = [(depth, level, first_seed + i // 2) for i in range(0, games, GAMES_PER_PART)]
	with Pool(PROCESSES) as pool:
		wins = sum(pool.starmap(play_part, parts, chunksize=1))
	games = len(parts) * GAMES_PER_PART
	luck = 1.96 * sqrt(0.25 / games)  # between two equal players the result stays this close to 50% in 95 of 100 tournaments
	with open(path, "w") as file:
		file.write(f"# play_sage.py {depth} {level} {games} {first_seed}\n")
		file.write("player,depth,opponent,opponent_level,games,wins,win_rate,luck\n")
		file.write(f"beta,{depth},sage,{level},{games},{wins},{wins / games},{luck:.4f}\n")
	print(f"Beta Yuli with depth {depth} won {100 * wins / games:.1f}% of {games} games against Open Sage, {level}.")
