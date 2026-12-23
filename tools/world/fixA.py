import sys
p = sys.argv[1]
t = open(p, encoding='utf-8').read()
def rep(a, b):
    global t
    assert t.count(a) == 1, (t.count(a), a[:60])
    t = t.replace(a, b)
rep("| 8 free pick-up kinds at 27 places | `PICKS` 65391–65418 | food, armour, bribe, bat, pistol, SMG |",
    "| 6 free pick-up kinds at 27 places | `PICKS` 65391–65418 | food, armour, bribe, bat, pistol, SMG |")
rep("All eight free pick-up kinds have fixed places and fixed contents;", "The 27 free pick-ups have fixed places and fixed contents;")
rep("losing all weapons when they cost $1,720 to replace is a walk to a table.", "losing all weapons when bat, pistol and SMG together cost $1,760 to replace is a walk to a table.")
rep("""**7. The city is full of shops and you cannot use one.** `Kit::shops()` (8124) lists 23 kinds of shop with names, awnings, neon and furnished rooms behind the glass (`shopRoom` 8850): a pawn shop, a check casher, a liquor store, a barber, sneakers, records. Not one can be entered, robbed, bought from or owned; no list of their positions is even kept. It is the biggest gap between what the world promises and what it does.""",
"""**7. The city is full of shops and you cannot use one.** `Kit::shops()` (8124) lists 23 kinds of shop with names, awnings, neon and furnished rooms behind the glass (`shopRoom` 8850): a pawn shop, a check casher, a liquor store, a barber, sneakers, records. I ran the game's own lot generator (`plan()` 11162, `modules()` 11335) in a console program: Manhattan has **366 such furnished shops, 325 of them open and 41 with the shutter down**, plus 5,078 painted shop windows, 148 bank fronts, 214 hotel doors and 139 parking garages with a real drive-in bay. Not one of the shops can be entered, robbed, bought from or owned, and no list of their positions is kept. It is the biggest gap between what the world promises and what it does, and section B4 shows that the list can be computed at start-up for almost nothing.""")
rep("""Status of this file: written in passes. If a part below says "to follow", the author was interrupted.""",
"""Status of this file: written in passes, part by part. If a part is missing at the end, the author was interrupted.""")
open(p, 'w', encoding='utf-8', newline='\n').write(t)
print('ok')
