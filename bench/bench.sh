#!/usr/bin/env bash
# Reproducible C++ vs Python benchmark for the RegTech validator.
# Usage: bench/bench.sh /path/to/regtech-compliance-engine [rows]
#   (the Python version: https://github.com/Sh1v4mKum4r/regtech-compliance-engine)
# Builds the C++ binary in Release mode, generates one shared dataset, checks that both
# validators report identical results, then prints median wall-clock times over 5 runs.
set -euo pipefail
PY_REPO=${1:?usage: bench/bench.sh /path/to/regtech-compliance-engine [rows]}
ROWS=${2:-100000}
HERE=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

cmake -S "$HERE" -B "$HERE/build" -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$HERE/build" --parallel >/dev/null
BIN="$HERE/build/regtech"

"$BIN" generate --count "$ROWS" --error-rate 0.15 --seed 42 --output "$TMP/tx.csv" >/dev/null
"$BIN" generate --count 10 --seed 42 --output "$TMP/tiny.csv" >/dev/null

python3 - "$BIN" "$HERE/rules.yaml" "$PY_REPO" "$TMP" "$ROWS" <<'EOF'
import json, statistics, subprocess, sys, time
binary, cpp_rules, py_repo, tmp, rows = sys.argv[1:]

def cpp(inp, out):
    return [binary, "validate", "--input", inp, "--rules", cpp_rules, "--output", out]

def py(inp, out):
    return ["python3", f"{py_repo}/tools/validate_transactions.py", "--input", inp,
            "--rules", f"{py_repo}/rules.yaml", "--output", out]

def median_time(cmd, n=5):
    times = []
    for _ in range(n):
        t = time.perf_counter()
        subprocess.run(cmd, cwd=py_repo, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
        times.append(time.perf_counter() - t)
    return statistics.median(times)

big, tiny = f"{tmp}/tx.csv", f"{tmp}/tiny.csv"
c_end, p_end = median_time(cpp(big, f"{tmp}/c.json")), median_time(py(big, f"{tmp}/p.json"))
cs, ps = json.load(open(f"{tmp}/c.json"))["summary"], json.load(open(f"{tmp}/p.json"))["summary"]
keys = ["total_transactions", "valid", "invalid", "total_errors", "severity_breakdown"]
same = all(cs[k] == ps[k] for k in keys)
c_start, p_start = median_time(cpp(tiny, f"{tmp}/c2.json")), median_time(py(tiny, f"{tmp}/p2.json"))

print(f"Results identical across validators: {same}")
print(f"{int(rows):,} rows, end to end (median of 5):   C++ {c_end:.2f}s   Python {p_end:.2f}s   -> {p_end / c_end:.1f}x")
print(f"Validation core (tools' own timers):   C++ {cs['processing_time_seconds']:.2f}s   Python {ps['processing_time_seconds']:.2f}s"
      f"   -> {ps['processing_time_seconds'] / cs['processing_time_seconds']:.1f}x")
print(f"Startup + 10 rows (median of 5):       C++ {c_start * 1000:.1f}ms   Python {p_start * 1000:.1f}ms   -> {p_start / c_start:.0f}x")
sys.exit(0 if same else 1)
EOF
