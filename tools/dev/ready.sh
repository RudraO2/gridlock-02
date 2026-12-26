#!/bin/bash
# ready.sh: makes a fresh Linux machine (every new cloud session is one) ready to work on the game: packages for the lab and its pictures, the shader compiler, the
# compiler of the Windows game. Two minutes the first time, seconds afterwards. Debian or Ubuntu. Says at the end what is still missing, and which branch one is on.
cd "$(git rev-parse --show-toplevel)" && mkdir -p work || exit 1
S=; [ "$(id -u)" = 0 ] || S=sudo
need=; for p in clang llvm lld glslc libegl1 libgl1-mesa-dri fonts-liberation fonts-dejavu; do dpkg -s "$p" >/dev/null 2>&1 || need="$need $p"; done
if [ -n "$need" ]; then
  echo "installing$need"
  $S apt-get update -qq >/dev/null 2>&1; DEBIAN_FRONTEND=noninteractive $S apt-get install -y -qq $need >/dev/null 2>&1 || echo "MISSING: apt could not install$need"
fi
python3 -c 'import PIL' 2>/dev/null || python3 -m pip install -q pillow >/dev/null 2>&1 || echo "MISSING: Pillow, for contact sheets (tools/dev/sheet.py)"
bash tools/setup.sh >/dev/null 2>&1 || echo "MISSING: the Windows compiler (tools/setup.sh)"
for c in clang++ glslc python3 gh; do command -v $c >/dev/null || echo "MISSING: $c"; done
bash tools/check.sh 2>&1 | tail -1
b=$(git rev-parse --abbrev-ref HEAD); echo "on $b at $(git log -1 --format='%h %s' | cut -c1-90)"
[ -f docs/reports/craft.md ] || { echo "THIS IS AN OLD STATE. All work is on ccr-6219c4dc-81r04n; the first lines of AGENTS.md there say how to get it"; exit 1; }
git merge-base --is-ancestor FETCH_HEAD HEAD 2>/dev/null || echo "behind what is on GitHub? git fetch origin $b && git merge --ff-only FETCH_HEAD"
echo "ready. Next: LAB_B=1 bash tools/lab/lab.sh (a minute and a half, in the background), then docs/STATUS.md"
