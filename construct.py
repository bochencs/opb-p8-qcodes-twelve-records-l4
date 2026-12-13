import json
from pathlib import Path


PRODUCT = ((0, 0, 0, 0), (0, 1, 2, 3), (0, 2, 3, 1), (0, 3, 1, 2))
SQUARE = (0, 1, 3, 2)


def random_words(seed):
    mask = (1 << 64) - 1
    while True:
        seed ^= (seed << 13) & mask
        seed ^= seed >> 7
        seed ^= (seed << 17) & mask
        yield (seed >> 23) & 0xffffffff


def transvection(rows, words):
    while True:
        bits = next(words)
        vector = [(bits >> (2 * pos)) & 3 for pos in range(len(rows[0]))]
        if sum(bool(value) for value in vector) % 2 == 0:
            break
    for row in rows:
        scalar = 0
        for value, coefficient in zip(row, vector):
            scalar ^= PRODUCT[value][SQUARE[coefficient]]
        for pos, coefficient in enumerate(vector):
            row[pos] ^= PRODUCT[scalar][coefficient]


def cyclic(period, fixed, seeds):
    blocks_count = len(seeds[0].split())
    generators = [''.join(char * period for char in row[:blocks_count]) + row[blocks_count:]
                  for row in fixed]
    padding = 'I' * (len(fixed[0]) - blocks_count)
    for seed in seeds:
        blocks = seed.split()
        for _ in range(3 if period == 7 else period - 1):
            generators.append(''.join(blocks) + padding)
            blocks = [block[-1] + block[:-1] for block in blocks]
    length = len(generators[0])
    return {'n': length, 'k': length - len(generators), 'd': 5, 'stabilizers': generators}


def construct25():
    words = random_words(92934)
    parts = []
    for length in (9, 8, 8):
        rows = [[int(pos // 2 == index) for pos in range(length)] for index in range(3)]
        for _ in range(40):
            transvection(rows, words)
        parts.append(rows)
    for _ in range(1189):
        transvection(parts[next(words) % 3], words)

    generators = []
    for index, rows in enumerate(parts):
        for row in rows:
            expanded = [PRODUCT[value][(1, 2, 3)[index * offset % 3]]
                        for value in row[:8] for offset in range(3)]
            expanded.append(row[8] if index == 0 else 0)
            for scale in (1, 2):
                generators.append(''.join('IXZY'[PRODUCT[scale][value]] for value in expanded))
    return {'n': 25, 'k': 7, 'd': 6, 'stabilizers': generators}


def triples(parts, distance):
    generators = []
    for index, rows in enumerate(parts):
        for row in rows:
            expanded = [PRODUCT['IXZY'.index(symbol)][(1, 2, 3)[index * offset % 3]]
                        for symbol in row for offset in range(3)]
            for scale in (1, 2):
                generators.append(''.join('IXZY'[PRODUCT[scale][value]] for value in expanded))
    return dict(n=24, k=24-len(generators), d=distance, stabilizers=generators)


def new_codes():
    seven = triples((('XZYXIYZI', 'XZIYZZIZ', 'IXZYZXZI'),
                     ('IIIZZIZX', 'YXIIZZXZ', 'YIZZYYXI'),
                     ('ZZXZXXII', 'XZYZIIII', 'YYZYIIXX', 'XXZZIYIZ')), 7)
    six = triples((('IYYIXZXX', 'YXIYIZXZ'),
                   ('XIYZXIYX', 'YZYZYXXZ'),
                   ('XIXZIXXX', 'XZIIYZZX', 'XXIXXXIY', 'ZXXYXXII')), 6)
    rows = six['stabilizers']
    reduced = dict(n=24, k=7, d=6, stabilizers=rows + ['XXXIIIIIIXXXIIIIIIIIIIII'])
    extended = dict(n=25, k=8, d=6, stabilizers=[row + 'I' for row in rows] + ['I'*24 + 'Z'])
    return [seven, reduced, six, extended]


def orbit(seed, polynomial, period, step=1):
    degree = polynomial.bit_length() - 1
    columns = []
    for left, right in zip(seed[::2], seed[1::2]):
        for _ in range(period):
            columns.append((left, right))
            for _ in range(step):
                left <<= 1
                right <<= 1
                if left >> degree:
                    left ^= polynomial
                if right >> degree:
                    right ^= polynomial
    for bit in range(degree):
        yield ''.join('IXZY'[((left >> bit) & 1) + 2 * ((right >> bit) & 1)]
                      for left, right in columns)


def construct27(distance):
    if distance == 7:
        components = [(7, [(0, 2, 0, 0, 1, 1), (2, 2, 0, 1, 0, 1), (2, 0, 3, 2, 2, 3)]),
                      (73, [(26, 4, 37, 25, 60, 17), (55, 22, 15, 60, 49, 45)]),
                      (3, [(1, 0, 0, 1, 0, 0), (1, 1, 1, 1, 0, 1), (1, 0, 0, 1, 0, 1)])]
    elif distance == 6:
        components = [(7, [(1, 1, 3, 0, 1, 0)]),
                      (73, [(16, 59, 63, 20, 37, 33), (45, 0, 34, 11, 5, 23)]),
                      (3, [(1, 1, 1, 0, 0, 0), (1, 1, 0, 0, 1, 0), (0, 1, 0, 1, 0, 1)])]
    else:
        raise ValueError('unsupported distance')
    rows = [row for polynomial, seeds in components for seed in seeds
            for row in orbit(seed, polynomial, 9)]
    return dict(n=27, k=27-len(rows), d=distance, stabilizers=rows)


def construct28():
    forward = [(1, 2, 1, 1, 0, 5, 0, 2), (4, 7, 6, 6, 7, 2, 1, 7), (4, 6, 2, 7, 7, 5, 4, 1)]
    reverse = [(4, 2, 2, 0, 4, 7, 5, 3), (1, 5, 4, 5, 2, 7, 6, 0), (1, 0, 7, 7, 1, 2, 6, 4)]
    rows = [row for step, seeds in ((1, forward), (6, reverse)) for seed in seeds
            for row in orbit(seed, 11, 7, step)]
    for mask in (37, 75, 153):
        rows.extend(orbit(tuple((mask >> bit) & 1 for bit in range(8)), 3, 7))
    return dict(n=28, k=7, d=7, stabilizers=rows)


def coverage_codes(parents):
    short, twenty, twenty_one, twenty_three = parents[:4]
    reduced = dict(twenty_three, k=9,
                   stabilizers=twenty_three['stabilizers'] + ['XXYXIIIIZIIIIIIIIIIIIII'])
    yield reduced
    for parent, lengths in ((short, (19, 20)), (twenty, (21, 22, 23)),
                            (twenty_one, (22, 23)), (reduced, (24,)),
                            (twenty_three, (24, 25))):
        for length in lengths:
            padding = length - parent['n']
            rows = [row + 'I' * padding for row in parent['stabilizers']]
            rows.extend('I' * pos + 'Z' + 'I' * (length - pos - 1)
                        for pos in range(parent['n'], length))
            yield dict(parent, n=length, stabilizers=rows)


if __name__ == '__main__':
    output = Path(__file__).parent / 'submission' / 'codes.json'
    output.parent.mkdir(exist_ok=True)
    codes = [
        cyclic(5, ['ZIXZI', 'XXIXX', 'YIYIY', 'ZYIIX'],
               ['XXXXI XIXZZ YZIZY', 'ZIXXZ IYZXI IXZIY']),
        cyclic(5, ['XYII'], ['IYZZY IYYII XIXYY ZZIII', 'IXYXY YZXYY IYZXI IYYYY',
                           'YIYZZ ZIXIY ZYXZZ XXIII']),
        cyclic(7, ['XIX'], ['XXIXIIX IXIIXXX ZYZIYXX', 'IYZZXYX XZXIZYY YYYIYII',
                          'IYZYXXZ YZZXIYX YZYXXZI', 'ZYXXZIY ZZXIYXY XZIYZYX']),
        cyclic(11, ['XYX', 'YIY', 'XXZ'], ['YXIIIIYZXZI XIYZZIIYYYX']),
        construct25(),
    ]
    codes.extend(coverage_codes(codes))
    codes.extend(new_codes())
    codes.extend(construct27(distance) for distance in (7, 6))
    codes.append(construct28())
    codes.sort(key=lambda code: (code['n'], code['k']))
    output.write_text(json.dumps({'codes': codes}, indent=4) + '\n')
