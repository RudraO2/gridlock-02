"""Offline check of every shader program that gridlock.cpp builds.

usage: python -I glsl_check.py <gridlock.cpp> [name filter]

Takes the GLSL strings and the makeProg() calls out of the source, puts each stage together exactly as compileStage() does and
hands it to glslc (OpenGL target, version 410 core). Also compares the outputs of each vertex stage with the inputs of its
fragment stage, which a compiler of single stages cannot see. Exit code 1 if anything is wrong.
"""
import concurrent.futures as cf
import os
import re
import shutil
import subprocess
import sys
import tempfile


GLSLC = shutil.which("glslc") or os.path.join(os.environ.get("LOCALAPPDATA", ""), r"Android\Sdk\ndk\28.2.13676358\shader-tools\windows-x86_64\glslc.exe")


def strings(text):
    return {m.group(1): m.group(2) for m in re.finditer(r'static const char \*(\w+) = R"GLSL\((.*?)\)GLSL"', text, re.S)}


def cexpr(e, src, env):
    """Evaluates the string expressions used as defines: literals, names of shader strings, ?: on known flags and std::string()."""
    e = e.strip()
    out, i = "", 0
    while i < len(e):
        c = e[i]
        if c == '"':
            j = i + 1
            s = ""
            while e[j] != '"':
                if e[j] == "\\":
                    s += {"n": "\n", '"': '"', "\\": "\\"}[e[j + 1]]
                    j += 2
                else:
                    s += e[j]
                    j += 1
            out += s
            i = j + 1
        elif c.isalpha() or c == "_":
            m = re.match(r"[\w:]+", e[i:])
            w = m.group(0)
            i += len(w)
            if w in ("std::string", "std"):
                continue
            if w in env:
                out += env[w]
            elif w in src:
                out += src[w]
        else:
            i += 1
    return out


def programs(text, src):
    fam = ["P_BASE", "P_GROUND", "P_WALL", "P_RICH", "P_CUT", "P_PANE"]
    body = text[text.index("struct Renderer {"):]
    extra = re.search(r'std::string\("#define COLOUR\\n#define "\) \+ fam\[f\] \+ "\\n" \+ \(f == FM_CUT \|\| f == FM_BASE \? BURN_GLSL : ""\) \+ \(f == FM_CUT \|\| f == FM_RICH \? LEAF_GLSL : ""\) \+ \(f == FM_CUT \? WOOD_GLSL : f == FM_RICH \? CANOPY_GLSL : ""\) \+ defs\);', body)
    if not extra:
        print("note: the defines of the scene families are written differently now; the checker's copy may be out of date")
    progs = []
    for k, f in enumerate(fam):
        d = "#define COLOUR\n#define " + f + "\n" + (src["BURN_GLSL"] if f in ("P_CUT", "P_BASE") else "") + (src["LEAF_GLSL"] if f in ("P_CUT", "P_RICH") else "") + (src["WOOD_GLSL"] if f == "P_CUT" else src["CANOPY_GLSL"] if f == "P_RICH" else "")
        progs.append((f, src["VS_SCENE"], src["FS_SCENE"], d, False, True))
        progs.append((f + " lean", src["VS_SCENE"], src["FS_SCENE"], d + "#define LOW\n", False, True))  # the quality Low
        if f != "P_PANE":
            progs.append((f + " low", src["VS_SCENE"], src["FS_SCENE"], d + "#define LOW\n#define MIRROR\n", False, True))
    for m in re.finditer(r"=\s*makeProg\(", text):
        i = m.end()
        depth, j, args, cur, q = 1, i, [], "", False
        while depth:
            c = text[j]
            if q:
                cur += c
                if c == "\\":
                    cur += text[j + 1]
                    j += 1
                elif c == '"':
                    q = False
            elif c == '"':
                q = True
                cur += c
            elif c == "(":
                depth += 1
                cur += c
            elif c == ")":
                depth -= 1
                if depth:
                    cur += c
            elif c == "," and depth == 1:
                args.append(cur)
                cur = ""
            else:
                cur += c
            j += 1
        args.append(cur)
        args = [a.strip() for a in args]
        if args[0].startswith("fam"):
            continue
        name = cexpr(args[0], src, {})
        progs.append((name, cexpr(args[1], src, {}), cexpr(args[2], src, {}), cexpr(args[3], src, {}) if len(args) > 3 else "",
                      len(args) > 4 and args[4] == "true", not (len(args) > 5 and args[5] == "false")))
    return progs


def preprocess(code):
    """Just enough of the preprocessor for the varying check."""
    out, stack, defs = [], [], set()

    def val(e):
        e = re.sub(r"defined\s*\(\s*(\w+)\s*\)", lambda m: "1" if m.group(1) in defs else "0", e)
        e = e.replace("&&", " and ").replace("||", " or ").replace("!", " not ")
        return bool(eval(e, {"__builtins__": {}}, {}))

    for l in code.split("\n"):
        s = l.strip()
        on = all(stack)
        if s.startswith("#ifdef"):
            stack.append(s.split()[1] in defs)
        elif s.startswith("#ifndef"):
            stack.append(s.split()[1] not in defs)
        elif s.startswith("#if"):
            stack.append(val(s[3:].split("//")[0]))
        elif s.startswith("#else"):
            stack[-1] = not stack[-1]
        elif s.startswith("#endif"):
            stack.pop()
        elif on:
            if s.startswith("#define"):
                defs.add(re.split(r"[\s(]", s[8:].strip())[0])
            elif not s.startswith("#"):
                out.append(re.sub(r"//.*", "", l))
    return "\n".join(out)


def varyings(code, kind):
    r = {}
    depth = 0
    flat_code = ""
    for c in code:  # only what stands outside of functions
        if c == "{":
            depth += 1
        if depth == 0:
            flat_code += c
        if c == "}":
            depth -= 1
            if depth == 0:
                flat_code += ";"
    for m in re.finditer(r"(?:^|;)\s*((?:flat\s+)?)" + kind + r"\s+(\w+)\s+([\w\s,]+);", flat_code):
        for n in m.group(3).split(","):
            r[n.strip()] = (m.group(1).strip(), m.group(2))
    # one after the other on a line: "in vec3 a; in vec4 b;" needs an overlapping look
    for part in flat_code.split(";"):
        m = re.match(r"\s*((?:flat\s+)?)" + kind + r"\s+(\w+)\s+([\w\s,]+)$", part) or re.match(r"\s*" + kind + r"\s+(\w+)\s+([\w\s,]+)$", part)
        if m and len(m.groups()) == 3:
            for n in m.group(3).split(","):
                r[n.strip()] = (m.group(1).strip(), m.group(2))
        m = re.match(r"\s*(flat\s+)" + kind + r"\s+(\w+)\s+([\w\s,]+)$", part)
        if m:
            for n in m.group(3).split(","):
                r[n.strip()] = ("flat", m.group(2))
    return r


def one(job):
    name, stage, code, tmp = job
    f = os.path.join(tmp, re.sub(r"\W+", "_", name) + "." + stage)
    with open(f, "w", newline="\n") as o:
        o.write(code)
    p = subprocess.run([GLSLC, "-fshader-stage=" + ("vertex" if stage == "vert" else "fragment"), "-std=410core", "--target-env=opengl",
                        "-fauto-map-locations", "-fauto-bind-uniforms", "-o", f + ".spv", f], capture_output=True, text=True)
    size = os.path.getsize(f + ".spv") if p.returncode == 0 else 0
    return name, stage, p.returncode, p.stderr.replace(f, name + "." + stage), size, code


def swallowed(src):
    """Comments that have code in them. The shaders have long lines: a // put into the middle of one silently switches off all that follows it there."""
    out = []
    for name, code in src.items():
        for line in code.splitlines():
            note = line.partition("//")[2]
            if re.search(r"\b[\w.]+\s*[-+*/]?=\s*[^=;]+;|\b(return|discard|break|continue)\b[^.]*;|[{}]", note):
                out.append((name, note.strip()))
    return out


def main():
    text = open(sys.argv[1], encoding="utf-8", newline="").read().replace("\r\n", "\n")
    want = sys.argv[2] if len(sys.argv) > 2 else ""
    src = strings(text)
    progs = programs(text, src)
    bad = 0
    for name, note in swallowed(src):
        print(f"{name}: a comment swallows code: // {note[:200]}")
        bad += 1
    keep = os.environ.get("GLSL_KEEP")
    with tempfile.TemporaryDirectory() as t:
        tmp = keep or t
        os.makedirs(tmp, exist_ok=True)
        jobs = []
        for name, vs, fs, defs, vc, fc in progs:
            if want and want not in name:
                continue
            v = "#version 410 core\n" + defs + (src["GLSL_COMMON"] if vc else "") + vs
            f = "#version 410 core\n" + defs + (src["GLSL_COMMON"] if fc else "") + fs
            jobs += [(name, "vert", v, tmp), (name, "frag", f, tmp)]
            a, b = varyings(preprocess(v), "out"), varyings(preprocess(f), "in")
            for k, q in b.items():
                if k not in a:
                    print(f"{name}: fragment input {k} is not written by the vertex stage")
                    bad += 1
                elif a[k] != q:
                    print(f"{name}: {k} is {a[k]} in the vertex stage and {q} in the fragment stage")
                    bad += 1
        with cf.ThreadPoolExecutor(3) as ex:
            for name, stage, rc, err, size, code in ex.map(one, jobs):
                if rc:
                    bad += 1
                    print(f"--- {name}.{stage} FAILED\n{err[:3000]}")
                    for ln in sorted({int(x) for x in re.findall(r":(\d+): error", err)})[:4]:
                        print(f"   line {ln}: {code.splitlines()[ln - 1][:400]}")
                else:
                    print(f"ok  {name}.{stage}  {size} bytes" + ("  " + err.strip()[:300] if err.strip() else ""))
    print("all good" if not bad else f"{bad} problems")
    sys.exit(1 if bad else 0)


main()
