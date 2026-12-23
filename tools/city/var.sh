# var.sh <name> <places> [more switches]: pictures with the shader texts of citywork/v_<name>.cpp and the tool built from my branch, into shots/city-try/<name>
S="work"
n=$1; k=$2; shift 2; mkdir -p "$S/agents/shots/city-try/$n"
bash "$S/citywork/cap.sh" -n -g "$S/citywork/v_$n.cpp" -o "$S/agents/shots/city-try/$n" -k "$k" -p "$@" 2>&1 | grep -v "^    " | grep -i -E "error|warn|fail|stop|built|flicker|done|syntax" | tail -8
python -I "$S/citywork/cost.py" base city-try/$n "$k"
