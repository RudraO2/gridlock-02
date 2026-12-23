# ed.py: edits the CRLF game file from a python snippet; use: from ed import Ed; with Ed(path) as e: e.rep(a, b)
class Ed:
    def __init__(s, p='gridlock.cpp'): s.p = p
    def __enter__(s):
        t = open(s.p, encoding='utf-8', newline='').read()
        s.crlf = '\r\n' in t
        s.t = t.replace('\r\n', '\n'); s.o = s.t
        return s
    def rep(s, a, b, n=1):
        assert s.t.count(a) == n, (s.t.count(a), a[:100])
        s.t = s.t.replace(a, b)
    def __exit__(s, et, ev, tb):
        if et: return False
        open(s.p, 'w', encoding='utf-8', newline='').write(s.t.replace('\n', '\r\n') if s.crlf else s.t)
        print('edited', s.p)
