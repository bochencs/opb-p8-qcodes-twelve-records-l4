# Search log

## Targets

Scanned the 136 open table entries from Markus Grassl's Code Tables (`codetables.de`, November 1, 2026 benchmark snapshot), applying the `rule1126` checker's adjusted record of 5 at `(23,9)`. The independent check `XXYXIIIIZIIIIIIIIIIIIII` gives the matching code `[[23,9,5]]`. Adjoining checks, appending fixed qubits and applying the usual one-unit distance loss when puncturing the nine initial records yielded no further guaranteed improvement. Tensoring a Bell pair adds two qubits and two checks, leaving the number of logical qubits unchanged.

## Triple blocks

The successful search split eight triples into three Hermitian components. A binary generator pair represents one row over GF(4). Each component starts with disjoint pairs of ones. Random even-weight directions give unitary transvections. The walk changes one component at a time, keeping the others fixed. A zero column in a component gives a commuting error on one triple; proportional columns give one on two triples. The pure-code filter excludes zero columns at both distances and proportional columns at distance seven.

`search.cpp` packs the two bits of each field symbol together. It stores the syndromes of the identity and every error of weight one or two, rejecting any collision. For distance six it tests every weight-three syndrome against this set. For distance seven it also rejects collisions between weight-three errors. Common multiplication by a nonzero field element permutes the errors and multiplies their syndromes by that element. The triple loop therefore normalizes the first coefficient to one and, for distance seven, marks all three scalar multiples of the result. A collision gives a nonzero centralizer element below the target weight; conversely any such element splits into two errors tested by the filter.

The dimension split `(3,3,4)` yielded `[[24,4,7]]`; `(2,2,4)` yielded `[[24,8,6]]`. The latter gave two further improvements: adjoining an independent commuting X check and appending a fixed qubit. The appended-qubit code is degenerate. Puncturing the distance-six parent gives only the record distance at `(23,9)`.

Eight longer-length GF(4) walks of 15 million trials each tested lengths 25–28. Mixed binary and quaternary triple components and five-cycle searches, including a length-30 trial, also yielded no further improvement in those runs.

## Three nine-cycles

Factor the binary rotation into components of orders 1, 3 and 9. Their field degrees are 1, 2 and 6. Each seed is a vector of three X/Z pairs. The two nonconstant components use independent Hermitian walks over GF(4) and GF(64). Each walk starts from coordinate X rows and takes 50 warm-up steps. The field moduli and row expansion are in `Proof.md`.

For distance seven, vary the three binary fixed rows by symplectic transvections. Test all errors of weight at most three for distinct syndromes. For distance six, use 14 nonconstant bits and tag each error by its six binary block parities. Two errors colliding on the nonconstant bits must be distinguished by the fixed rows. A precomputed bit mask for each tag difference selects which of the 135 isotropic three-spaces distinguish it. Intersect the masks for every collision among errors of weight at most two, then for triples against this same table. It suffices to rotate one occupied position in the last occupied block of a triple to the end of that block: rotation preserves the fixed parities and acts invertibly on the nonconstant syndrome.

## Four seven-cycles

Split the nonconstant part into two reciprocal GF(8) components of three seeds each. Start with disjoint paired coordinate bases and take 120 warm-up moves, then five random elementary column moves per trial. Compare 13,134 rotation representatives of nonzero errors of weight at most three. Normalize each 18-bit nonconstant syndrome to the smallest integer in its orbit. A zero nonconstant syndrome gives a collision between an error and a rotation of itself. For equal normalized syndromes of different representatives, the fixed component must distinguish their eight-bit block parities. Filter the 11,475 isotropic binary three-spaces using bit masks for these parity differences.

| Replay | Walk seed | First successful trial | Code |
| --- | ---: | ---: | --- |
| `27-7` | 342239 | 3,714,786 | `[[27,6,7]]` |
| `27-6` | 176235 | 1,187,319 | `[[27,10,6]]` |
| `28-7` | 991235 | 555,988 | `[[28,7,7]]` |

Adding a fixed coordinate to the four seven-cycles gave a length-29 search with two fixed-check bits assigned to the extra qubit. No further record emerged from 42 million trials.

For each new parent, breadth-first expansion from the zero syndrome by single-qubit syndromes reached every syndrome by weight `d-1`. A proper subspace of its stabilizer therefore leaves some nonzero original syndrome undetected at weight below `d`. Such an error cannot be in the smaller stabilizer. Simply removing checks from these parents cannot preserve their distance.

## Verification

The unmodified checker tested 1,191,212 supports across 23 distinct cells. It returned gain 12, table gain 13, raw score 13.0, milestone L4 and score 100.0. The exact enumerators independently confirm every claimed distance.
