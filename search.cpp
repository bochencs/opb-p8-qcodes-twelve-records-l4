#include <array>
#include <atomic>
#include <cstdint>
#include <iostream>
#include <memory>
#include <mutex>
#include <string_view>
#include <thread>
#include <vector>

using Row = std::array<unsigned, 12>;
using Component = std::vector<Row>;
using Triple = std::array<Component, 3>;
constexpr unsigned product[4][4] = {{0, 0, 0, 0}, {0, 1, 2, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}};
std::atomic<bool> solved[32][8]{};
std::mutex output;

struct Walk {
    std::uint64_t state;
    unsigned next() {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return static_cast<unsigned>(state >> 23);
    }

    void step(Component &part, unsigned length) {
        unsigned bits;
        do {
            bits = next() & ((1u << (2 * length)) - 1);
        } while (__builtin_parity((bits | (bits >> 1)) & 0x555555));
        Row direction{};
        for (unsigned pos = 0; pos < length; ++pos) direction[pos] = (bits >> (2 * pos)) & 3;
        for (auto &row : part) {
            unsigned scalar = 0;
            for (unsigned pos = 0; pos < length; ++pos) {
                unsigned value = direction[pos];
                scalar ^= product[row[pos]][product[value][value]];
            }
            for (unsigned pos = 0; pos < length; ++pos) row[pos] ^= product[scalar][direction[pos]];
        }
    }
};

unsigned omega(unsigned value) {
    unsigned high = value & 0xaaaaa;
    return ((value & 0x55555) << 1) ^ (high >> 1) ^ high;
}

bool suitable(const Component &part, unsigned distance, unsigned length, unsigned blocks) {
    Row columns{};
    for (unsigned pos = 0; pos < length; ++pos) {
        unsigned value = 0;
        for (const auto &row : part) value = (value << 2) | row[pos];
        if (!value) return false;
        if (distance == 7 || pos >= blocks) {
            for (unsigned prev = 0; prev < pos; ++prev) {
                if (columns[prev] == value || columns[prev] == omega(value) ||
                    columns[prev] == (value ^ omega(value))) return false;
            }
        }
        columns[pos] = value;
    }
    return true;
}

struct Filter {
    std::vector<unsigned> seen;
    unsigned stamp = 0;
    explicit Filter(unsigned checks) : seen(1u << checks) {}

    bool accepts(const Triple &parts, unsigned distance, unsigned length) {
        unsigned syndromes[30][3]{};
        unsigned cyclic = length - length % 3;
        unsigned shift = 0;
        for (unsigned index = 0; index < 3; ++index) {
            for (const auto &row : parts[index]) {
                for (unsigned pos = 0; pos < cyclic; ++pos) {
                    unsigned factor = 1 + (index * pos) % 3;
                    syndromes[pos][0] |= product[row[pos / 3]][factor] << shift;
                }
                if (!index) for (unsigned pos = cyclic; pos < length; ++pos)
                    syndromes[pos][0] |= row[cyclic / 3 + pos - cyclic] << shift;
                shift += 2;
            }
        }
        seen[0] = ++stamp;
        for (unsigned pos = 0; pos < length; ++pos) {
            auto &line = syndromes[pos];
            line[1] = omega(line[0]);
            line[2] = line[0] ^ line[1];
            for (unsigned value : line) {
                if (seen[value] == stamp) return false;
                seen[value] = stamp;
                for (unsigned prev = 0; prev < pos; ++prev) {
                    for (unsigned other : syndromes[prev]) {
                        unsigned sum = value ^ other;
                        if (seen[sum] == stamp) return false;
                        seen[sum] = stamp;
                    }
                }
            }
        }
        for (unsigned first = 2; first < length; ++first) {
            for (unsigned second = 1; second < first; ++second) {
                for (unsigned middle : syndromes[second]) {
                    unsigned pair = syndromes[first][0] ^ middle;
                    for (unsigned third = 0; third < second; ++third) {
                        for (unsigned last : syndromes[third]) {
                            unsigned value = pair ^ last;
                            if (seen[value] == stamp) return false;
                            if (distance == 7) {
                                seen[value] = seen[omega(value)] = seen[value ^ omega(value)] = stamp;
                            }
                        }
                    }
                }
            }
        }
        return true;
    }
};

void search(unsigned worker, unsigned length, unsigned distance, unsigned fixed, unsigned left, unsigned right, unsigned trials) {
    Walk walk{92934 + 191 * worker + trials};
    Filter filter(2 * (fixed + left + right));
    Triple parts{Component(fixed), Component(left), Component(right)};
    unsigned blocks = length / 3;
    unsigned sizes[] = {blocks + length % 3, blocks, blocks};
    auto &done = solved[length][distance];
    for (unsigned index = 0; index < 3; ++index) {
        auto &part = parts[index];
        for (unsigned row = 0; row < part.size(); ++row) part[row][2 * row] = part[row][2 * row + 1] = 1;
        for (unsigned step = 0; step < 40; ++step) walk.step(part, sizes[index]);
        while (!suitable(part, distance, sizes[index], blocks)) walk.step(part, sizes[index]);
    }
    for (unsigned trial = 1; trial <= trials && !done; ++trial) {
        unsigned index = walk.next() % 3;
        auto &part = parts[index];
        do {
            walk.step(part, sizes[index]);
        } while (!suitable(part, distance, sizes[index], blocks));
        if (!filter.accepts(parts, distance, length) || done.exchange(true)) continue;
        std::lock_guard<std::mutex> guard(output);
        std::cout << "length " << length << ", distance " << distance << ", worker " << worker << ", trial " << trial << '\n';
        for (unsigned component = 0; component < 3; ++component) {
            for (const auto &row : parts[component]) {
                for (unsigned pos = 0; pos < sizes[component]; ++pos) std::cout << "IXZY"[row[pos]];
                std::cout << ' ';
            }
            std::cout << '\n';
        }
        std::cout << std::flush;
    }
}

using Seed = std::array<unsigned, 6>;
using Lines = std::array<std::array<unsigned, 3>, 27>;
using Fixed = std::array<unsigned, 3>;

struct Orbit {
    unsigned size, degree;
    unsigned multiply[64][64]{}, conjugate[64]{};
    std::vector<Seed> basis;

    Orbit(unsigned bits, unsigned dimension) : size(1u << bits), degree(bits), basis(dimension) {
        unsigned polynomial = bits == 6 ? 73 : 7;
        for (unsigned left = 0; left < size; ++left) {
            for (unsigned right = 0; right < size; ++right) {
                unsigned value = left;
                for (unsigned mask = right; mask; mask >>= 1) {
                    if (mask & 1) multiply[left][right] ^= value;
                    value <<= 1;
                    if (value & size) value ^= polynomial;
                }
            }
        }
        for (unsigned value = 0; value < size; ++value) {
            unsigned power = value;
            for (unsigned step = 0; step < bits / 2; ++step) power = multiply[power][power];
            conjugate[value] = power;
        }
        for (unsigned row = 0; row < dimension; ++row) basis[row][2 * row] = 1;
    }

    unsigned hermitian(const Seed &left, const Seed &right) const {
        unsigned value = 0;
        for (unsigned pos = 0; pos < 6; ++pos)
            value ^= multiply[left[pos]][conjugate[right[pos ^ 1]]];
        return value;
    }

    void step(Walk &walk) {
        Seed direction;
        do {
            for (auto &value : direction) value = walk.next() & (size - 1);
        } while (hermitian(direction, direction));
        for (auto &row : basis) {
            unsigned scalar = hermitian(row, direction);
            for (unsigned pos = 0; pos < 6; ++pos) row[pos] ^= multiply[direction[pos]][scalar];
        }
    }

    void expand(Lines &lines, unsigned shift) const {
        for (const auto &row : basis) {
            for (unsigned pos = 0; pos < 6; ++pos) {
                unsigned value = row[pos];
                for (unsigned offset = 0; offset < 9; ++offset) {
                    lines[9 * (pos / 2) + offset][pos % 2] |= value << shift;
                    value = multiply[value][2];
                }
            }
            shift += degree;
        }
    }
};

bool orthogonal(unsigned left, unsigned right) {
    return !__builtin_parity(((left >> 1) & right & 85) ^ ((right >> 1) & left & 85));
}

std::vector<Fixed> isotropicTriples(unsigned blocks) {
    std::vector<Fixed> spaces;
    unsigned limit = 1u << (2 * blocks);
    for (unsigned first = 1; first < limit; ++first) {
        for (unsigned second = first + 1; second < limit; ++second) {
            if ((first ^ second) < second || !orthogonal(first, second)) continue;
            for (unsigned last = second + 1; last < limit; ++last) {
                if ((last ^ first) < last || (last ^ second) < last || (last ^ first ^ second) < last) continue;
                if (orthogonal(first, last) && orthogonal(second, last)) spaces.push_back({first, second, last});
            }
        }
    }
    return spaces;
}

struct FixedSpaces {
    using Mask = std::array<std::uint64_t, 3>;
    std::vector<Fixed> spaces;
    Mask all{}, allowed[64]{};
    unsigned stamps[16384]{}, heads[16384]{}, links[3242]{}, labels[3242]{};

    FixedSpaces() : spaces(isotropicTriples(3)) {
        for (unsigned index = 0; index < spaces.size(); ++index) {
            auto bit = std::uint64_t{1} << (index % 64);
            all[index / 64] |= bit;
            for (unsigned tag = 0; tag < 64; ++tag)
                for (unsigned row : spaces[index])
                    if (__builtin_parity(tag & row)) allowed[tag][index / 64] |= bit;
        }
    }

    bool find(const Lines &lines, unsigned trial, Fixed &result) {
        Mask valid = all;
        unsigned count = 0;
        auto check = [&](unsigned value, bool insert) {
            unsigned key = value & 16383, tag = value >> 14;
            unsigned head = stamps[key] == trial ? heads[key] : 0;
            for (unsigned link = head; link; link = links[link]) {
                const auto &keep = allowed[tag ^ labels[link]];
                for (unsigned word = 0; word < 3; ++word) valid[word] &= keep[word];
                if (!(valid[0] | valid[1] | valid[2])) return false;
            }
            if (insert) {
                stamps[key] = trial;
                heads[key] = ++count;
                links[count] = head;
                labels[count] = tag;
            }
            return true;
        };
        check(0, true);
        for (unsigned pos = 0; pos < 27; ++pos) {
            for (unsigned value : lines[pos]) {
                if (!check(value, true)) return false;
                for (unsigned prev = 0; prev < pos; ++prev)
                    for (unsigned other : lines[prev]) if (!check(value ^ other, true)) return false;
            }
        }
        for (unsigned first = 8; first < 27; first += 9) {
            for (unsigned second = 1; second < first; ++second) {
                for (unsigned head : lines[first]) for (unsigned middle : lines[second]) {
                    unsigned pair = head ^ middle;
                    for (unsigned third = 0; third < second; ++third)
                        for (unsigned last : lines[third]) if (!check(pair ^ last, false)) return false;
                }
            }
        }
        for (unsigned word = 0; word < 3; ++word) {
            if (valid[word]) {
                result = spaces[64 * word + __builtin_ctzll(valid[word])];
                return true;
            }
        }
        return false;
    }
};

bool distanceSeven(const Lines &lines, std::vector<unsigned> &seen, unsigned trial) {
    seen[0] = trial;
    for (unsigned pos = 0; pos < 27; ++pos) {
        for (unsigned value : lines[pos]) {
            if (seen[value] == trial) return false;
            seen[value] = trial;
            for (unsigned prev = 0; prev < pos; ++prev) {
                for (unsigned other : lines[prev]) {
                    unsigned pair = value ^ other;
                    if (seen[pair] == trial) return false;
                    seen[pair] = trial;
                }
            }
        }
    }
    for (unsigned first = 2; first < 27; ++first) {
        for (unsigned second = 1; second < first; ++second) {
            for (unsigned head : lines[first]) for (unsigned middle : lines[second]) {
                unsigned pair = head ^ middle;
                for (unsigned third = 0; third < second; ++third) {
                    for (unsigned last : lines[third]) {
                        unsigned value = pair ^ last;
                        if (seen[value] == trial) return false;
                        seen[value] = trial;
                    }
                }
            }
        }
    }
    return true;
}

bool nineCycles(unsigned distance) {
    bool seven = distance == 7;
    Walk walk{seven ? 342239u : 176235u};
    Orbit third(2, seven ? 3 : 1), ninth(6, 2);
    FixedSpaces choices;
    Fixed fixed{};
    Seed columns{1, 0, 2, 0, 4, 0};
    std::vector<unsigned> seen(1u << 21);
    for (unsigned step = 0; step < 50; ++step) {
        third.step(walk);
        ninth.step(walk);
    }
    for (unsigned trial = 1; trial <= 6000000; ++trial) {
        if (seven) {
            if (walk.next() % 3) ninth.step(walk);
            else third.step(walk);
            unsigned bits = walk.next(), sum = 0;
            for (unsigned pos = 0; pos < 6; ++pos) if ((bits >> pos) & 1) sum ^= columns[pos];
            for (unsigned pos = 0; pos < 6; ++pos) if ((bits >> pos) & 1) columns[pos ^ 1] ^= sum;
        } else {
            ninth.step(walk);
            third.step(walk);
        }
        Lines lines{};
        third.expand(lines, 0);
        ninth.expand(lines, seven ? 6 : 2);
        for (unsigned pos = 0; pos < 27; ++pos) {
            for (unsigned col = 0; col < 2; ++col) {
                unsigned index = 2 * (pos / 9) + col;
                lines[pos][col] |= seven ? columns[index] << 18 : 1u << (14 + index);
            }
            lines[pos][2] = lines[pos][0] ^ lines[pos][1];
        }
        if (seven) {
            if (!distanceSeven(lines, seen, trial)) continue;
            for (unsigned row = 0; row < 3; ++row)
                for (unsigned pos = 0; pos < 6; ++pos) fixed[row] |= ((columns[pos] >> row) & 1) << pos;
        } else if (!choices.find(lines, trial, fixed)) continue;
        std::cout << "length 27, distance " << distance << ", trial " << trial << '\n';
        for (const auto *part : {&third, &ninth}) {
            for (const auto &row : part->basis) {
                for (unsigned value : row) std::cout << value << ' ';
                std::cout << '\n';
            }
        }
        for (unsigned row : fixed) {
            for (unsigned pos = 0; pos < 6; ++pos) std::cout << ((row >> pos) & 1) << ' ';
            std::cout << '\n';
        }
        return true;
    }
    return false;
}

struct SevenCycles {
    using Block = std::array<unsigned, 8>;
    using Error = std::array<unsigned, 3>;
    static constexpr unsigned keys = 1u << 18;
    static constexpr unsigned words = (11475 + 63) / 64;
    Walk walk{991235};
    Block basis[6]{};
    unsigned multiply[8][8]{}, power[7]{}, normal[keys]{};
    unsigned stamps[keys]{}, heads[keys]{}, links[13135]{}, labels[13135]{};
    std::vector<Fixed> spaces;
    std::uint64_t keep[256][words]{};
    std::vector<Error> errors;

    void enumerateFixed() {
        spaces = isotropicTriples(4);
        for (unsigned index = 0; index < spaces.size(); ++index) {
            for (unsigned tag = 1; tag < 256; ++tag) {
                for (unsigned row : spaces[index]) {
                    if (__builtin_parity(row & tag)) keep[tag][index / 64] |= std::uint64_t{1} << (index % 64);
                }
            }
        }
    }

    void enumerateErrors(Error error, unsigned weight, unsigned support, unsigned start) {
        unsigned rotated = support;
        bool canonical = true;
        for (unsigned step = 1; step < 7; ++step) {
            constexpr unsigned low = 1u | (1u << 7) | (1u << 14) | (1u << 21);
            rotated = ((rotated & low) << 6) | ((rotated & ~low) >> 1);
            if (rotated < support) canonical = false;
        }
        if (weight && canonical) errors.push_back(error);
        if (weight == 3) return;
        for (unsigned pos = start; pos < 28; ++pos) {
            for (unsigned col = 1; col <= 3; ++col) {
                error[weight] = 3 * pos + col;
                enumerateErrors(error, weight + 1, support | (1u << pos), pos + 1);
            }
        }
    }

    SevenCycles() {
        enumerateFixed();
        enumerateErrors({}, 0, 0, 0);
        for (unsigned left = 0; left < 8; ++left) {
            for (unsigned right = 0; right < 8; ++right) {
                unsigned value = left;
                for (unsigned mask = right; mask; mask >>= 1) {
                    if (mask & 1) multiply[left][right] ^= value;
                    value <<= 1;
                    if (value & 8) value ^= 11;
                }
            }
        }
        power[0] = 1;
        for (unsigned step = 1; step < 7; ++step) power[step] = multiply[power[step - 1]][2];
        for (unsigned key = 1; key < keys; ++key) {
            normal[key] = key;
            for (unsigned step = 1; step < 7; ++step) {
                unsigned value = 0;
                for (unsigned row = 0; row < 6; ++row) {
                    unsigned digit = (key >> (3 * row)) & 7;
                    value |= multiply[digit][power[row < 3 ? step : 7 - step]] << (3 * row);
                }
                if (value < normal[key]) normal[key] = value;
            }
        }
        for (unsigned row = 0; row < 6; ++row) basis[row][row < 3 ? row : row ^ 1] = 1;
    }

    void step() {
        unsigned bits = walk.next(), first = bits & 7, second = (bits >> 3) & 7;
        if (first == second) return;
        unsigned scalar = 1 + (bits >> 6) % 7;
        for (unsigned row = 0; row < 3; ++row) basis[row][first] ^= multiply[scalar][basis[row][second]];
        for (unsigned row = 3; row < 6; ++row) basis[row][second ^ 1] ^= multiply[scalar][basis[row][first ^ 1]];
    }

    bool check(unsigned trial, Fixed &result) {
        unsigned lines[85]{}, tags[85]{};
        for (unsigned pos = 0; pos < 28; ++pos) {
            unsigned base = 3 * pos + 1;
            for (unsigned col = 0; col < 2; ++col) {
                for (unsigned row = 0; row < 6; ++row) {
                    unsigned value = basis[row][2 * (pos / 7) + col];
                    unsigned factor = power[row < 3 ? pos % 7 : (28 - pos) % 7];
                    lines[base + col] |= multiply[value][factor] << (3 * row);
                }
            }
            lines[base + 2] = lines[base] ^ lines[base + 1];
            for (unsigned col = 0; col < 3; ++col) tags[base + col] = (col + 1) << (2 * (pos / 7));
        }
        unsigned count = 0, total = 0, list[256];
        bool forbidden[256]{};
        for (auto [first, second, third] : errors) {
            unsigned key = normal[lines[first] ^ lines[second] ^ lines[third]];
            if (!key) return false;
            unsigned tag = tags[first] ^ tags[second] ^ tags[third];
            unsigned head = stamps[key] == trial ? heads[key] : 0;
            for (unsigned link = head; link; link = links[link]) {
                unsigned diff = tag ^ labels[link];
                if (!diff) return false;
                if (!forbidden[diff]) {
                    forbidden[diff] = true;
                    list[total++] = diff;
                }
            }
            stamps[key] = trial;
            heads[key] = ++count;
            links[count] = head;
            labels[count] = tag;
        }
        for (unsigned word = 0; word < words; ++word) {
            std::uint64_t valid = ~std::uint64_t{0};
            for (unsigned index = 0; index < total && valid; ++index) valid &= keep[list[index]][word];
            if (valid) {
                result = spaces[64 * word + __builtin_ctzll(valid)];
                return true;
            }
        }
        return false;
    }

    bool run() {
        if (errors.size() != 13134 || spaces.size() != 11475) return false;
        for (unsigned warmup = 0; warmup < 120; ++warmup) step();
        for (unsigned trial = 1; trial <= 1500000; ++trial) {
            for (unsigned move = 0; move < 5; ++move) step();
            Fixed fixed{};
            if (!check(trial, fixed)) continue;
            std::cout << "length 28, distance 7, trial " << trial << '\n';
            for (const auto &row : basis) {
                for (unsigned value : row) std::cout << value << ' ';
                std::cout << '\n';
            }
            for (unsigned value : fixed) std::cout << value << ' ';
            std::cout << '\n';
            return true;
        }
        return false;
    }
};

int main(int argc, char **argv) {
    std::string_view mode = argc == 2 ? argv[1] : "";
    if (mode == "27-6") return nineCycles(6) ? 0 : 1;
    if (mode == "27-7") return nineCycles(7) ? 0 : 1;
    if (mode == "28-7") return std::make_unique<SevenCycles>()->run() ? 0 : 1;
    std::vector<std::thread> workers;
    if (argc == 1) {
        for (unsigned worker = 0; worker < 8; ++worker) {
            unsigned job = worker % 2;
            workers.emplace_back(search, worker, 24, 6 + job, 2 + job, 2 + job, 4, 2000000);
        }
    } else if (mode == "extended") {
        workers.emplace_back(search, 0, 25, 6, 2, 2, 4, 15000000);
        workers.emplace_back(search, 1, 25, 6, 3, 2, 3, 15000000);
        workers.emplace_back(search, 2, 25, 6, 4, 2, 2, 15000000);
        workers.emplace_back(search, 3, 26, 6, 3, 2, 3, 15000000);
        workers.emplace_back(search, 4, 26, 7, 4, 3, 3, 15000000);
        workers.emplace_back(search, 5, 27, 7, 4, 3, 3, 15000000);
        workers.emplace_back(search, 6, 27, 6, 2, 2, 4, 15000000);
        workers.emplace_back(search, 7, 28, 7, 4, 3, 3, 15000000);
    } else {
        std::cerr << "usage: search [27-6|27-7|28-7|extended]\n";
        return 2;
    }
    for (auto &worker : workers) worker.join();
    return argc > 1 || (solved[24][6] && solved[24][7]) ? 0 : 1;
}
