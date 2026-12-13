# Construction and verification

All twelve improvements are measured against the benchmark's `rule1126` baseline derived from Markus Grassl's Code Tables (`codetables.de`, November 1, 2026 snapshot, adjusted at `(23,9)` for `[[23,9,5]]`).

## Binary representation

Ignore global phases and use $I=(0,0)$, $X=(1,0)$, $Z=(0,1)$ and $Y=(1,1)$. For two rows $u=(x,z)$ and $v=(x',z')$, let

$$
[u,v]=x\cdot z'+z\cdot x' \pmod 2.
$$

`verify.py` checks that all pairs of rows have zero product. It enumerates all binary sums of the $m=n-k$ rows in Gray-code order. The zero vector occurs exactly once in each enumeration, so every generator set is independent. The span $S$ is isotropic of dimension $m$, and the common positive eigenspace has dimension $2^{n-m}$.

## Orbit generators

For the four distance-five parents, `cyclic` expands a short fixed row by repeating its first symbols over whole blocks, leaving any trailing fixed coordinates unchanged. The remaining seeds are split into blocks of length $p$. Apply the same one-position right rotation to every block, padding the fixed coordinates with identities. Include shifts starting at zero, with the following counts:

| Length | Period | Fixed rows | Seeds | Shifts per seed | Rank |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 17 | 5 | 4 | 2 | 4 | 12 |
| 20 | 5 | 1 | 3 | 4 | 13 |
| 21 | 7 | 1 | 4 | 3 | 13 |
| 23 | 11 | 3 | 1 | 10 | 13 |

The seed strings in `construct.py` and these rules specify every row. The rank and commutation checks use the expanded strings directly.

## Hermitian constructions at lengths 24 and 25

Write $\mathbb F_4=\{0,1,\omega,\omega^2\}$ with $\omega^2=\omega+1$, represented by the integers 0 through 3 in that order. Map these symbols to $I,X,Z,Y$. The binary symplectic form is the trace of the Hermitian product $h(u,v)=\sum_i u_i v_i^2$.

Start each component with rows supported on disjoint pairs, with both entries equal to one. They are Hermitian self-orthogonal. For even-weight $v$, the map

$$
u\longmapsto u+h(u,v)v
$$

preserves the product: the two cross terms cancel and $h(v,v)=0$. The walks in `construct25` and `search.cpp` use only such maps.

For component $j=0,1,2$, replace each of the first eight symbols $a$ by $(a,a\omega^j,a\omega^{2j})$. For `construct25` alone, append the ninth symbol for component zero and zero otherwise. Within a component the product is preserved because three equals one in characteristic two. Between different components the product vanishes by $1+\omega+\omega^2=0$. Take each expanded row and its multiple by $\omega$ as binary generators.

| Parameters | Component lengths | Component dimensions | Binary rank |
| --- | --- | --- | ---: |
| `[[24,4,7]]` | 8, 8, 8 | 3, 3, 4 | 20 |
| `[[24,8,6]]` | 8, 8, 8 | 2, 2, 4 | 16 |
| `[[25,7,6]]` | 9, 8, 8 | 3, 3, 3 | 18 |

The length-24 component bases appear in `new_codes` before expansion. The verifier checks their expanded binary generators directly.

## Two consequences of the length-24 distance-six code

For `[[24,7,6]]`, add the row acting by $X$ on positions 1–3 and 10–12 (one-based) and by identity elsewhere. It commutes with every check and raises the binary rank to 17. If $S'$ is this larger stabilizer, then $(S')^\perp\setminus S'\subseteq S^\perp\setminus S$, so distance cannot decrease.

For `[[25,8,6]]`, append an identity to every original generator and add a single $Z$ on position 25. A commuting Pauli has only $I$ or $Z$ there. Multiplying by the new check removes that last symbol without increasing weight. Every old logical Pauli extends by identity, proving equality of distances. The new code has a weight-one stabilizer.

## Nine- and seven-cycle codes

The `orbit` function uses polynomial-basis integers: bit $i$ is the coefficient of $t^i$. A seed contains one pair $(a_b,b_b)$ per block. In position $j$ of block $b$, starting with $j=0$, write the two field elements

$$
(a_b t^{sj}, b_b t^{sj}) \pmod{f(t)}.
$$

For each coefficient index from zero to $\deg f-1$, read out the two bits as the binary Pauli pair. Thus each seed contributes $\deg f$ rows. The integer moduli 3, 7, 73 and 11 encode $t+1$, $t^2+t+1$, $t^6+t^3+1$ and $t^3+t+1$, respectively. The modulus 3 gives constant blocks.

| Code | Blocks | Modulus, step, number of seeds | Rank |
| --- | --- | --- | ---: |
| `[[27,6,7]]` | 3 of length 9 | (7,1,3), (73,1,2), (3,1,3) | 21 |
| `[[27,10,6]]` | 3 of length 9 | (7,1,1), (73,1,2), (3,1,3) | 17 |
| `[[28,7,7]]` | 4 of length 7 | (11,1,3), (11,6,3), (3,1,3) | 21 |

For length 27, the two nonconstant components have orders 3 and 9. Their conjugations are squaring and raising to the eighth power, respectively, both sending $t$ to its inverse. The search preserves the Hermitian form $\sum_b(a_b\overline{b'_b}+b_b\overline{a'_b})$ by isotropic transvections. For length 28, step 6 is the inverse of step 1 in the order-seven group. The search applies elementary column additions to the forward seeds and the inverse transpose, with each pair interchanged, to the reverse seeds. This preserves their cross pairing. In both constructions the fixed rows span an isotropic binary space. The expanded rows are checked directly for commutation and independence, independently of the search parametrization.

## Additional distance-five cells

Adjoin `XXYXIIIIZIIIIIIIIIIIIII` to `[[23,10,5]]`. The expanded rank is 14, and the new row commutes with every original row. The same inclusion of logical sets used at length 24 gives distance at least five. There are 641 centralizer elements and one stabilizer at weight five, so the distance is exactly five.

The ten other matching cells append individually Z-stabilized qubits to the following parents. Iterating the fixed-qubit argument preserves both the distance and the number of minimum-weight logical Paulis, since a nonidentity on any appended qubit increases the weight.

| Parent $(n,k)$ | New lengths with the same $k$ |
| --- | --- |
| 17, 5 | 19, 20 |
| 20, 7 | 21, 22, 23 |
| 21, 8 | 22, 23 |
| 23, 9 | 24 |
| 23, 10 | 24, 25 |

## Exact distance

Let $A_i$ count elements of $S$ of weight $i$, and $B_j$ count elements of $S^\perp$ of weight $j$. For any Pauli $v$, the average of $(-1)^{[u,v]}$ over $u\in S$ is one if $v\in S^\perp$ and zero otherwise. Sum this identity over all $v$ with formal weight variable $t$. A zero coordinate of $u$ contributes $1+3t$ and a nonzero coordinate contributes $1-t$, since two of the three nonidentity symbols anticommute. Thus

$$
\sum_j B_j t^j=2^{-m}\sum_i A_i(1+3t)^{n-i}(1-t)^i.
$$

`verify.py` expands these polynomials with integer binomial coefficients, checking exact divisibility. The difference $B_j-A_j$ counts nontrivial logical Paulis up to phase, without identifying distinct stabilizer translates. The first positive difference gives the exact distance.

| Parameters $(n,k)$ | First nonzero stabilizer weight | Distance | Logical Paulis at distance |
| ---: | ---: | ---: | ---: |
| 17, 5 | 8 | 5 | 420 |
| 20, 7 | 8 | 5 | 588 |
| 21, 8 | 10 | 5 | 651 |
| 23, 10 | 12 | 5 | 1155 |
| 24, 4 | 8 | 7 | 792 |
| 24, 7 | 6 | 6 | 1067 |
| 24, 8 | 12 | 6 | 2004 |
| 25, 7 | 10 | 6 | 513 |
| 25, 8 | 1 | 6 | 2004 |
| 27, 6 | 9 | 7 | 927 |
| 27, 10 | 12 | 6 | 2358 |
| 28, 7 | 11 | 7 | 1393 |

Independently, the official checker tests each support $T$ of size $d-1$. It compares $2|T|-\operatorname{rank}(S|_T)$ with $m-\operatorname{rank}(S|_{T^c})$. These are the dimensions of the centralizer and stabilizer restricted to elements supported entirely on $T$. Equality for every such support excludes every lower-weight logical Pauli.
