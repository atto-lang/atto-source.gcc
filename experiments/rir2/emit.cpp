// Standalone C++17 build-time filter for the GCC C baseline.
#include <array>
#include <cstdio>
#include <string_view>
#include <utility>
#include <vector>

namespace {
struct Row { char op; int dst, src; };

int number(std::string_view s) {
    if (s.size() != 2 || s.find_first_not_of("0123456789") != s.npos)
        return -1;
    return 10 * (s[0] - '0') + s[1] - '0';
}

void emit(const std::vector<Row>& rows, int bits, int count, bool reverse) {
    std::printf("void rir2_%s(uint64_t *r) {\n", reverse ? "inverse" : "forward");
    // Keep a map of current SSA names. A swap only exchanges names.
    std::array<int, 16> current{};
    for (int i = 0; i < count; ++i) {
        current[i] = i;
        std::printf("  const uint%d_t v%d = (uint%d_t)r[%d];\n", bits, i, bits, i);
    }
    int next = count;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto [op, d, s] = rows[reverse ? rows.size()-1-i : i];
        if (op == 'w') {
            std::swap(current[d], current[s]);
            continue;
        }
        const char symbol = op == 'x' ? '^' : ((op == 's') == reverse ? '+' : '-');
        std::printf("  const uint%d_t v%d = (uint%d_t)((uint64_t)v%d %c (uint64_t)v%d);\n",
                    bits, next, bits, current[d], symbol, current[s]);
        current[d] = next++;
    }
    for (int i = 0; i < count; ++i)
        std::printf("  r[%d] = v%d;\n", i, current[i]);
    std::puts("}");
}
}

int main() {
    std::array<char, 11 + 256 * 6 + 1> buffer{};
    const auto length = std::fread(buffer.data(), 1, buffer.size(), stdin);
    if (std::ferror(stdin)) return 2;
    std::string_view input(buffer.data(), length);
    if (length < 17 || length == buffer.size() || (length - 11) % 6 ||
        input.substr(0, 5) != "RIR2 " || input[7] != ' ' || input[10] != '\n')
        return 1;
    const int bits = number(input.substr(5, 2)), count = number(input.substr(8, 2));
    if ((bits != 8 && bits != 16 && bits != 32 && bits != 64) ||
        count < 2 || count > 16) return 1;
    std::vector<Row> rows;
    for (input.remove_prefix(11); !input.empty(); input.remove_prefix(6)) {
        const int d = number(input.substr(1, 2)), s = number(input.substr(3, 2));
        if (std::string_view("asxw").find(input[0]) == input.npos ||
            input[5] != '\n' || d < 0 || s < 0 || d >= count || s >= count || d == s)
            return 1;
        rows.push_back({input[0], d, s});
    }
    std::puts("#include <stdint.h>");
    emit(rows, bits, count, false);
    emit(rows, bits, count, true);
    return std::fflush(stdout) || std::ferror(stdout) ? 2 : 0;
}
