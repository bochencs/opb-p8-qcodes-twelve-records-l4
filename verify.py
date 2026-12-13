import json
from math import comb
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(code):
    length = code['n']
    rank = length - code['k']
    rows = []
    for row in code['stabilizers']:
        require(len(row) == length and set(row) <= set('IXYZ'), 'invalid stabilizer string')
        left = sum((char in 'XY') << pos for pos, char in enumerate(row))
        right = sum((char in 'ZY') << pos for pos, char in enumerate(row))
        for prev_left, prev_right in rows:
            require(((left & prev_right) ^ (right & prev_left)).bit_count() % 2 == 0, 'noncommuting generators')
        rows.append((left, right))
    require(len(rows) == rank, 'generator count mismatch')
    counts = [0] * (length + 1)
    left = right = 0
    counts[0] = 1
    for index in range(1, 1 << rank):
        add_left, add_right = rows[(index & -index).bit_length() - 1]
        left ^= add_left
        right ^= add_right
        counts[(left | right).bit_count()] += 1
    require(counts[0] == 1, 'dependent generators')
    dual = []
    for weight in range(length + 1):
        total = sum(count * (-1)**overlap * 3**(weight - overlap)
                    * comb(source, overlap) * comb(length - source, weight - overlap)
                    for source, count in enumerate(counts) if count
                    for overlap in range(weight + 1))
        value, remainder = divmod(total, 1 << rank)
        require(not remainder and value >= counts[weight], 'invalid MacWilliams transform')
        dual.append(value)
    distance = next(weight for weight in range(1, length + 1)
                    if dual[weight] > counts[weight])
    print(f"[[{length},{code['k']},{distance}]]: {dual[distance] - counts[distance]} minimum logical Paulis")
    print('Stabilizer:', counts)
    print('Centralizer:', dual)
    print('Exact distance:', distance)
    require(distance == code['d'], 'distance mismatch')


if __name__ == '__main__':
    path = Path(__file__).parent / 'submission' / 'codes.json'
    entries = json.loads(path.read_text())['codes']
    require(len({(code['n'], code['k']) for code in entries}) == len(entries), 'duplicate cell')
    work = sum(comb(code['n'], code['d'] - 1) for code in entries)
    require(work <= 60000000, 'support budget exceeded')
    for entry in entries:
        verify(entry)
    print(f'{len(entries)} cells, {work} supports')
