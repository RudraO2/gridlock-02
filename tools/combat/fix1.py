import sys
p = sys.argv[1]
s = open(p, encoding='utf-8').read()
def rep(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a)
    s = s.replace(a, b)
rep("STATUS: draft in progress. Sections 1 and 2 are written, the rest follows.",
    "STATUS: draft in progress. Sections 1 and 2 are written, the rest follows section by section.")
rep("and only 30 % of that reaches the hero (56921 and following), so .066 or .039 of the health bar.",
    "and only 30 % of that reaches the hero (56925), so .066 or .039 of the health bar.")
rep("- No enemy reloads, throws, changes weapon or drops anything.",
    "- Thugs with guns exist only as code: `Police::gang()` (59003) has no caller, `goon()` (67093) always passes `WP_FISTS`, and the armed crews of getaway cars (`crooks()`, 59524) flee and turn on the hero only when he hits one (58294).\n- No enemy reloads, throws, changes weapon or drops anything.")
rep("The flames hurt nobody and light nothing.", "The flames throw light, but they hurt nobody and set nothing on fire.")
open(p, 'w', encoding='utf-8', newline='\n').write(s)
