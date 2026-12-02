#!/usr/bin/env python3
"""lives.py PICTURE.png KIT -- the lives a game starts with, in a picture
of the console's screen (256 x 192, a snap of test/run.sh's model) of the
floor plan the game shows after 1 is pressed (TIME counting down from 10):
the little agents on its X-LIFE line, counted. 3 lives show 3 of them.
0: not that screen (its "X-LIFE:" isn't there).

KIT is the starter kit's folder, for its tools/png256.py, which reads the
picture.
"""
import os
import sys

sys.path.insert(0, os.path.join(sys.argv[2], "tools"))
import png256  # noqa: E402

# "X-LIFE:" as the model's picture has it, x 8-61, y 53-59
LABEL = [
    "......................................................",
    ".#....#..........#.........#.....######..######.......",
    ".#....#..........#.........#.....##......##........##.",
    "..####...######..#.........#.....#####...#####.....##.",
    "..#..#...........##........##....#.......#............",
    ".##..##..........##........##....#.......#.........##.",
    ".##..##..........######....##....#.......######....##.",
]
LX, LY = 8, 53
# the agents' row, right of it: each 7 pixels wide, 8 apart, from x 65; on
# this line of them each is 5 pixels with 3 dark between
Y, X0 = 56, 62

w, h, rows = png256.read(sys.argv[1])
seen = ["".join("#" if rows[LY + j][LX + i] != (0, 0, 0) else "." for i in range(len(LABEL[0])))
        for j in range(len(LABEL))]
if seen != LABEL:
    print(0)
    sys.exit(0)
row = [rows[Y][x] != (0, 0, 0) for x in range(X0, w)]
print(sum(1 for i, on in enumerate(row) if on and (i == 0 or not row[i - 1])))
