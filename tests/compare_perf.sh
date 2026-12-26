#!/usr/bin/env bash
# Run on Linux with IT++ available through the compiler's normal search paths
# or pass ITPP_CXXFLAGS and ITPP_LIBS as space-separated flags.
set -euo pipefail
cd "$(dirname "$0")/.."
driver=tests/perf_regression.cpp
dump=
unit=ms
sources=(cordic.cpp qr2x2.cpp sig_itpp_cov.cpp quan_fxp/cpp/quan_fxp.cpp)
if [[ ${1:-} == --batch ]]; then
    shift
    driver=tests/batch_regression.cpp
    dump=batch/result
    sources=()
elif [[ ${1:-} == --scalar ]]; then
    shift
    driver=tests/scalar_regression.cpp
    dump=arithmetic/intermediate_product
    unit=ns
    sources=()
fi
base=${1:-d6b1f90e779d0e8cdcec9e58d83b318c6df2dc74}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp"/{src,base,new}
git archive "$base" -- '*.cpp' '*.h' ':!itpp-4.3.1.tar' ':!external' | tar -x -C "$tmp/src"
read -ra includes <<< "${ITPP_CXXFLAGS:-}"
read -ra libs <<< "${ITPP_LIBS:--litpp}"
read -ra extra <<< "${CXXFLAGS:-}"
build() {
    local src=$1 out=$2
    local modules=("$src"/{sig_vec,sig_file,sig_fx}.cpp)
    for path in "${sources[@]}"; do modules+=("$src/$path"); done
    "${CXX:-g++}" -include cstdint -std=c++17 -O3 -ffunction-sections -fdata-sections \
        "${extra[@]}" -I"$src" -Iexternal/nlohmann_json/include "${includes[@]}" \
        "$driver" "${modules[@]}" -Wl,--gc-sections "${libs[@]}" -o "$out/test"
    (cd "$out" && ./test >bits)
    test -s "$out/bits"
}
build "$tmp/src" "$tmp/base"
build . "$tmp/new"
cmp "$tmp/base/bits" "$tmp/new/bits"
echo "Matched $(( $(wc -c < "$tmp/new/bits") / 8 )) double outputs"
if [[ -n $dump ]]; then
    for ext in hex txt; do
        file="output_data/$dump.$ext"
        test -s "$tmp/base/$file"
        cmp "$tmp/base/$file" "$tmp/new/$file"
    done
    echo "Matched hex and text dumps"
fi
for ((i=1; i<=${REPEATS:-5}; ++i)); do
    order=(base new)
    if ((i % 2 == 0)); then order=(new base); fi
    for version in "${order[@]}"; do
        (cd "$tmp/$version" && ./test --bench >"log$i")
    done
done
python3 - "$tmp/base" "$tmp/new" "$unit" <<'PY'
from pathlib import Path
from statistics import median
import sys

def read(path):
    times = {}
    section = ''
    for row in path.read_text().splitlines():
        fields = row.split()
        if not fields:
            continue
        if fields[0] == '==':
            section = fields[1] + '.' if fields[1] in ('Scalar','Vector','Matrix') else ''
        elif fields[0] not in ('Operation','to_sc(slice)'):
            times[section + fields[0]] = float(fields[1])
    # Only add the existing SIG timings, counting the shared cube copy once.
    if 'op_real' in times:
        times['existing total'] = sum(t for k,t in times.items() if k not in ('op_real', 'op_complex', 'public_vectoring'))
        times['arithmetic subtotal'] = sum(
            t for k,t in times.items()
            if k in ('cmul','cfir') or k.startswith(('Scalar.', 'Vector.', 'Matrix.')))
    elif 'matrix_product' in times:
        times['batch total'] = sum(times.values())
    return times

def summarize(folder):
    runs = [read(p) for p in Path(folder).glob('log[0-9]*')]
    return {key: median(run[key] for run in runs) for key in runs[0]}

base, new = map(summarize,sys.argv[1:3])
unit = sys.argv[3]
print(f"{'test':<22} {'base '+unit:>10} {'new '+unit:>10} {'speedup':>9}")
for key, t in base.items():
    print(f"{key:<22} {t:10.3f} {new[key]:10.3f} {t / new[key]:8.2f}x")
PY
