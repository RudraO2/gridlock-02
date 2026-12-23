#!/bin/bash
# Linux without a graphics card: Wine, a software renderer (Mesa) and the shader compiler, so that the capture tool of gfx-speed can take real pictures.
# Debian or Ubuntu, as root; two minutes. Afterwards: bash tools/cloud/see.sh
set -e; cd "$(dirname "$0")/../.."; W="$PWD/work/cloud"; mkdir -p "$W"
apt-get update -qq || true
apt-get install -y -qq wine64 glslc libgl1-mesa-dri xvfb fonts-liberation python3-pil python3-numpy python3-fonttools >/dev/null
bash tools/setup.sh
# A display of its own that nobody sees, and a fresh Wine. The empty environment matters: with the caller's variables this Wine crashes at the start.
pgrep -f 'Xvfb :9 ' >/dev/null || (Xvfb :9 -screen 0 1700x1000x24 >/dev/null 2>&1 &)
sleep 1; [ -d "$W/wine/drive_c/windows/Fonts" ] || env -i PATH="$PATH" HOME="$W" WINEPREFIX="$W/wine" DISPLAY=:9 WINEDEBUG=-all timeout 100 /usr/lib/wine/wine64 wineboot -i || true
# The game asks Windows for Arial by name. Its free twin gets that name, here on this machine only.
/usr/bin/python3 - "$W/wine/drive_c/windows/Fonts" <<'P'
import glob, sys
from fontTools.ttLib import TTFont
src = {f.rsplit('-', 1)[1][:-4]: f for f in glob.glob('/usr/share/fonts/truetype/liberation*/LiberationSans-*.ttf')}
for style in ('Regular', 'Bold'):
    f = TTFont(src[style])
    for n in f['name'].names:
        if n.nameID in (1, 3, 4, 6, 16): n.string = n.toUnicode().replace('Liberation Sans', 'Arial').replace('LiberationSans', 'Arial')
    f.save(f'{sys.argv[1]}/arial{style}.ttf')
P
echo "ready: bash tools/cloud/see.sh -k turtle,skynight"
