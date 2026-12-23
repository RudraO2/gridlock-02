Where the processor time of a picture goes. A tool of the workshop, never merged into the game.

  python -I clocks.py <worktree> <folder for the copy> marks.txt      a copy of the game with a clock in front of the lines that marks.txt names
  bash ../capture/capture.sh <folder for the copy> -k midtown         builds and runs it; the table comes before the line of the picture

marks.txt: name ||| beginning of the line, or @ and its number ||| which hit. "none" stops the clock, "-" ends the picture.
marks_baseline.txt fits the unchanged game (commit 1e0f171): it uses line numbers.
ed.py: exact replacements in the game file that keep its line endings.
