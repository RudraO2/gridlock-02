# apply.sh <patch>: rep.py once no compiler holds my file any more
S="work"; cd "$S/agents/gfx-city"
for i in $(seq 1 200); do python - <<'PY' && break; sleep 2; done
import sys
try: open("gridlock.cpp","r+b").close()
except OSError: sys.exit(1)
PY
python "$S/citywork/rep.py" gridlock.cpp < "$1"
