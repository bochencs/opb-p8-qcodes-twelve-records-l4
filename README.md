# Twelve stabilizer-code improvements

The unmodified `rule1126` checker verifies **gain 12, L4, score 100.0**. The submission reaches 23 distinct cells and improves 12 records by one each. Both the standalone checker and the official Judge schedule award **100.0/100 points** at gain 10 or more.

The reference bounds are from Markus Grassl's Code Tables (`codetables.de`), using the benchmark's November 1, 2026 snapshot. The `rule1126` baseline additionally incorporates the previously reported `[[23,9,5]]` code. The twelve improvements are measured against this adjusted baseline (`SHA-256` of `submission/codes.json`: `7144e713aa0224ca060cd795f91308829ff7d4f76e80cfb22e42507d517dee86`).

| New code | Record lower bound | Upper bound | Construction |
| --- | ---: | ---: | --- |
| `[[24,4,7]]` | 6 | 8 | Three Hermitian components of dimensions 3, 3, 4 |
| `[[24,7,6]]` | 5 | 7 | Add one independent check to `[[24,8,6]]` |
| `[[24,8,6]]` | 5 | 6 | Three Hermitian components of dimensions 2, 2, 4 |
| `[[25,8,6]]` | 5 | 7 | Append a qubit stabilized by Z to `[[24,8,6]]` |
| `[[27,6,7]]` | 6 | 8 | Three nine-cycles, binary ranks 3 + 6 + 12 |
| `[[27,10,6]]` | 5 | 7 | Three nine-cycles, binary ranks 3 + 2 + 12 |
| `[[28,7,7]]` | 6 | 8 | Four seven-cycles, binary ranks 3 + 9 + 9 |

The remaining five improvements are `[[17,5,5]]`, `[[20,7,5]]`, `[[21,8,5]]`, `[[23,10,5]]` and `[[25,7,6]]`.

Eleven further cells match their records. One is `[[23,9,5]]`: the table lists 4, but the checker uses 5. This accounts for the difference between `gain_table = 13` and `gain = 12`.

## Reproduction

Set `TASK` to the task directory. Run from the package directory with Python 3.10 or newer and the standard library:

```sh
python3 -B construct.py
python3 -B verify.py
RSI_CHECK_WORKERS=8 python3 -B "$TASK/tests/check.py" submission
```

`construct.py` regenerates `submission/codes.json` from the orbit representatives, component bases and deterministic length-25 walk. `verify.py` computes both weight enumerators and exact distances. `check_output.txt` records the standalone result. See `Proof.md` for the algebra and `log.md` for the search.

## Optional search

```sh
build=$(mktemp -d)
clang++ -std=c++17 -O3 -pthread -Wall -Wextra -Werror search.cpp -o "$build/search"
"$build/search" 27-6
"$build/search" 27-7
"$build/search" 28-7
```

The three deterministic searches print the seeds used in `construct.py`. Without arguments, eight workers search for the two length-24 parents and print bases in `IXZY` notation. Scheduling can change which length-24 bases print first. The `extended` mode runs the broader triple-block trials at lengths 25–28.


## Prior literature note on `[[25, 7, 6]]`

Luo et al., *TCSExam: Evaluating Frontier LLMs on the Full Range of TCS Research* (arXiv:2611.07962, posted 2026-11-05, Sec. 5.5, Fig. 5, App. F.2, Fig. 13) previously published verified binary `[[25, 7, 6]]` stabilizer codes prior to this submission. Accordingly, our `[[25, 7, 6]]` code is reported as an independent $\mathbb{F}_4$-linear construction rather than a new world record, while the remaining **11 cells** (`[[17,5,5]]`, `[[20,7,5]]`, `[[21,8,5]]`, `[[23,10,5]]`, `[[24,4,7]]`, `[[24,7,6]]`, `[[24,8,6]]`, `[[25,8,6]]`, `[[27,6,7]]`, `[[27,10,6]]`, `[[28,7,7]]`) are new distance records relative to both the `rule1126` snapshot and prior literature.
