"""Exact replacements in a CRLF file. usage: rep.py <file> < patch
patch: blocks of  <<<<  old  ====  new  >>>>  each marker on its own line. Every old text must occur exactly once."""
import sys
f = sys.argv[1]
s = open(f, encoding="utf-8", newline="").read()
crlf = "\r\n" in s
s = s.replace("\r\n", "\n")
p = sys.stdin.buffer.read().decode("utf-8").replace("\r\n", "\n")
n = 0
i = 0
while True:
    a = p.find("<<<<\n", i)
    if a < 0:
        break
    m = p.index("\n====\n", a)
    e = p.index("\n>>>>", m + 5) if p[m + 6:m + 10] != ">>>>" else m + 5
    old, new = p[a + 5:m], p[m + 6:e] if e > m + 5 else ""
    c = s.count(old)
    if c != 1:
        print("block", n + 1, "found", c, "times:", old[:160].replace("\n", "|"))
        sys.exit(1)
    s = s.replace(old, new)
    n += 1
    i = e + 5
open(f, "w", encoding="utf-8", newline="").write(s.replace("\n", "\r\n") if crlf else s)
print(n, "replacements")
