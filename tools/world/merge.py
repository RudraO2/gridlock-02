import sys, os, collections
R = sys.argv[1]
rows = [l.rstrip('\n').split(',') for l in open('plan.csv', encoding='utf-8')]
more = [l.rstrip('\n').split(',') for l in open('more.csv', encoding='utf-8')] if os.path.exists('more.csv') else []
def face(nx, ny):
    nx, ny = float(nx), float(ny)
    return 'E' if nx > .9 and abs(ny) < .1 else 'W' if nx < -.9 and abs(ny) < .1 else 'S' if ny > .9 else 'N' if ny < -.9 else 'B'
def line(items):
    return ' '.join(items)
o = ["x,z of the door or bay on the building line, then the side it faces (N = -z, S = +z, E = +x, W = -x, B = slanted Broadway front). Ground there is y .14, people stand at y 1.", "",
     "**Open furnished shops** (shutter up), by kind:", ""]
by = collections.OrderedDict()
for r in sorted((r for r in rows if r[0] == 'OLD' and r[3] == '0'), key=lambda r: (int(r[1]), float(r[4]), float(r[5]))):
    by.setdefault(r[2], []).append(f"({r[4]},{r[5]}){face(r[6], r[7])}")
for k, v in by.items(): o.append(f"- {k} ({len(v)}): " + line(v))
g = [r for r in rows if r[0] == 'GARAGE']
o += ["", f"**Parking garages with a drive-in bay** ({len(g)}): " + line(f"({r[4]},{r[5]}){face(r[6], r[7])}" for r in g)]
b = [r for r in rows if r[0] == 'BANK' and float(r[8]) >= 14]
o += ["", f"**Bank fronts at least 14 m wide** ({len(b)} of {sum(r[0] == 'BANK' for r in rows)}): " + line(f"({r[4]},{r[5]}){face(r[6], r[7])}" for r in b)]
h = [r for r in rows if r[0] == 'HOTEL' and (r[13].startswith('UPPER') or r[13].startswith("HELL"))]
o += ["", "**Hotel doors in the Upper Side and Hell's Kitchen:** " + '; '.join(f"{r[2]} ({r[4]},{r[5]}){face(r[6], r[7])} {r[13].title()}" for r in h)]
note = 'the output file is missing, run it again'
if more:
    c = collections.Counter(r[0] for r in more)
    deep = [r for r in more if r[0] == 'BANKDEEP']; jew = [r for r in more if r[0] == 'JEWEL' and r[6] == '0']
    pts = {(r[1], r[2]) for r in deep}
    seven = [('-101.0', '-53.8'), ('805.0', '-100.0'), ('955.0', '127.8'), ('1659.0', '-282.5'), ('453.0', '-433.9'), ('101.0', '575.5'), ('981.0', '585.6')]
    ok = [s for s in seven if s in pts]
    o += ["", f"**Banks with room for a lobby 9.5 m deep and 11 m wide** (computed at the last moment, not reviewed; {len(deep)}): " + line(f"({r[1]},{r[2]}){face(r[3], r[4])}" for r in deep),
          "", f"Of the seven banks named in C6, these {len(ok)} pass that test: " + (line(f"({a},{z})" for a, z in ok) or 'none') + ".",
          "", f"**Jewellers with the shutter up** (computed at the last moment, not reviewed; {len(jew)} of {c['JEWEL']}): " + line(f"({r[1]},{r[2]}){face(r[3], r[4])}" for r in jew)]
    note = "compiled and run without error; `more.csv` has " + ', '.join(f"{v} {k}" for k, v in sorted(c.items())) + " lines. Only the banks and jewellers were copied into the appendix; doors and walls have not been looked at, and no list of points has been checked with it yet."
w = open(R + '/world.md', encoding='utf-8').read(); x = open(R + '/world_rest.md', encoding='utf-8').read()
assert x.count('@@APPENDIX@@') == 1 and x.count('@@MORE@@') == 1 and '# Part B. The shared foundation' not in w
x = x.replace('@@APPENDIX@@', '\n'.join(o)).replace('@@MORE@@', note)
w = w.replace("- Part G says what is verified, what is only believed, and what is missing.", "- Part G says what is verified, what is only believed, and what is missing. Part H is a reference for placing things, then comes an appendix of computed positions.\n- The last section, \"Where to continue\", is for whoever takes over.")
w = w.replace("Status of this file: written in passes, part by part. If a part is missing at the end, the author was interrupted.", "Status of this file: saved when the work was paused. Part A is finished. Parts B to F are complete as a design, but points marked [U] are unverified and the full dialogue is not written.")
open(R + '/world.md', 'w', encoding='utf-8', newline='\n').write(w.rstrip('\n') + '\n\n---\n' + x)
t = open(R + '/world.md', encoding='utf-8').read()
assert '@@' not in t and t.rstrip().endswith('only target the player.')
os.remove(R + '/world_rest.md')
print(len(t), 'characters,', t.count('\n'), 'lines'); print(note); print([l for l in o if l.startswith('Of the seven')])
