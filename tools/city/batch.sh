# batch.sh <places> <names...>: measure several shader variants one after the other
S="work"; k=$1; shift
for v in "$@"; do echo "== $v"; bash "$S/citywork/var.sh" $v $k 2>&1 | grep -E "^($(echo $k | tr ',' '|')) |rror"; done; date
