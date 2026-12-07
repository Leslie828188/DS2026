#include "../../mystl/binary_tree.hpp"
#include "../../mystl/linear.hpp"
#include "../../mystl/priority_queue.hpp"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

using Count = std::uint64_t;
constexpr unsigned alphabet = 26;
using Frequencies = mystl::Vector<Count>;

int letter_index(char ch) {
    if (ch >= 'A' && ch <= 'Z') return ch - 'A';
    if (ch >= 'a' && ch <= 'z') return ch - 'a';
    return -1;
}

char letter(unsigned index) { return static_cast<char>('a' + index); }

std::string normalize(const std::string& text) {
    std::string filtered;
    for (char ch : text) {
        const int index = letter_index(ch);
        if (index >= 0) filtered.push_back(letter(static_cast<unsigned>(index)));
    }
    return filtered;
}

Count add(Count first, Count second) {
    if (second > std::numeric_limits<Count>::max() - first) {
        throw std::runtime_error("字母频数或位数超出范围");
    }
    return first + second;
}

Frequencies count_letters(std::istream& input) {
    Frequencies counts(alphabet, 0);
    for (char ch; input.get(ch);) {
        const int index = letter_index(ch);
        if (index >= 0) counts[index] = add(counts[index], 1);
    }
    if (input.bad()) throw std::runtime_error("读取建树语料失败");
    return counts;
}

Frequencies read_frequencies(std::istream& input) {
    Frequencies counts(alphabet, 0);
    mystl::Vector<bool> seen(alphabet, false);
    for (unsigned i = 0; i < alphabet; ++i) {
        char symbol;
        std::string number;
        if (!(input >> symbol >> number) || symbol < 'a' || symbol > 'z' ||
            seen[symbol - 'a'] || number.find_first_not_of("0123456789") != std::string::npos) {
            throw std::runtime_error("频数表应包含 26 个不同的小写字母及其非负频数");
        }
        counts[symbol - 'a'] = std::stoull(number);
        seen[symbol - 'a'] = true;
    }
    std::string extra;
    if (input >> extra || input.bad()) throw std::runtime_error("频数表含多余记录或读取失败");
    return counts;
}

struct Weight {
    Count count;
    unsigned min_letter;
};

using Tree = mystl::BinaryTree<Weight>;

struct Lighter {
    bool operator()(const Tree::Link& left, const Tree::Link& right) const {
        const auto& a = left->value;
        const auto& b = right->value;
        return a.count < b.count || (a.count == b.count && a.min_letter < b.min_letter);
    }
};

class Codec {
    Tree::Link root_;
    mystl::Vector<std::string> codes_{alphabet};

    void build_codes(const Tree::Node& node, std::string& prefix) {
        if (node.leaf()) {
            codes_[node.value.min_letter] = prefix.empty() ? "0" : prefix;
            return;
        }
        prefix.push_back('0');
        build_codes(*node.left, prefix);
        prefix.back() = '1';
        build_codes(*node.right, prefix);
        prefix.pop_back();
    }

public:
    explicit Codec(const Frequencies& counts) {
        mystl::BinaryHeap<Tree::Link, Lighter> pending;
        for (unsigned i = 0; i < alphabet; ++i) {
            if (counts[i]) pending.push(Tree::make_node({counts[i], i}));
        }
        if (pending.empty()) throw std::runtime_error("建树语料没有英文字母");

        while (pending.size() > 1) {
            auto left = pending.pop();
            auto right = pending.pop();
            const Count total = add(left->value.count, right->value.count);
            const auto smaller = left->value.min_letter < right->value.min_letter
                                 ? left->value.min_letter : right->value.min_letter;
            pending.push(Tree::make_node({total, smaller}, std::move(left), std::move(right)));
        }
        root_ = pending.pop();
        std::string prefix;
        build_codes(*root_, prefix);
    }

    const std::string& code(unsigned index) const { return codes_[index]; }

    mystl::Bitmap encode(const std::string& filtered) const {
        mystl::Bitmap bits;
        for (char ch : filtered) {
            const auto& word = codes_[ch - 'a'];
            if (word.empty()) throw std::runtime_error(std::string("码表未收录字母 ") + ch);
            for (char bit : word) bits.push(bit == '1');
        }
        return bits;
    }

    std::string decode(const mystl::Bitmap& bits) const {
        std::string restored;
        const auto* cursor = root_.get();
        for (std::size_t i = 0; i < bits.size(); ++i) {
            const bool bit = bits.test(i);
            if (root_->leaf()) {
                if (bit) throw std::runtime_error("单字母码表仅接受位 0");
            } else {
                cursor = bit ? cursor->right.get() : cursor->left.get();
            }
            if (cursor->leaf()) {
                restored.push_back(letter(cursor->value.min_letter));
                cursor = root_.get();
            }
        }
        if (cursor != root_.get()) throw std::runtime_error("位串末尾不是完整码字");
        return restored;
    }
};

void display(const Frequencies& counts, const std::string& text) {
    const Codec codec(counts);
    const auto filtered = normalize(text);
    const auto bits = codec.encode(filtered);
    const auto restored = codec.decode(bits);
    if (restored != filtered) throw std::logic_error("编解码回验失败");

    Count total = 0;
    Count payload = 0;
    std::cout << "字母 频数 码字\n";
    for (unsigned i = 0; i < alphabet; ++i) {
        if (!counts[i]) continue;
        const auto& code = codec.code(i);
        std::cout << letter(i) << ' ' << counts[i] << ' ' << code << '\n';
        total = add(total, counts[i]);
        for (std::size_t j = 0; j < code.size(); ++j) payload = add(payload, counts[i]);
    }
    std::cout << "训练字母数：" << total << "\n训练语料对应有效位数：" << payload
              << "\n编码位串：";
    for (std::size_t i = 0; i < bits.size(); ++i) std::cout << (bits.test(i) ? '1' : '0');
    std::cout << "\n有效位数：" << bits.size() << "\n位图字节数：" << bits.byte_size()
              << "\n解码文本：" << restored << "\n回验通过\n";
}

void demo() {
    std::cout << "=== aaabbc ===\n";
    std::istringstream tiny("aaabbc");
    display(count_letters(tiny), "aaabbc");

    std::cout << "\n=== 英文正文 ===\n";
    std::ifstream training("exp/exp2/data/training_letters.txt");
    std::istringstream fallback("A quiet library welcomes curious readers.");
    display(count_letters(training ? training : static_cast<std::istream&>(fallback)), "A library!");

    std::ifstream avalon("exp/exp2/data/avalon_frequencies.txt");
    if (avalon) {
        std::cout << "\n=== Avalon 参考频数 ===\n";
        display(read_frequencies(avalon), "Dream!");
    }

    std::cout << "\n=== 单字母 ===\n";
    std::istringstream single("aaaa");
    display(count_letters(single), "aa");
}

}

int main(int argc, char* argv[]) {
    try {
        if (argc == 1 || (argc == 2 && std::string(argv[1]) == "--demo")) {
            demo();
            return 0;
        }
        const bool frequency_file = std::string(argv[1]) == "--freq";
        const int file_argument = frequency_file ? 2 : 1;
        if (argc <= file_argument || argc > file_argument + 2) {
            throw std::runtime_error("用法：exp2 [--demo|[--freq] 语料或频数表 [待编码文本]]");
        }
        std::ifstream input(argv[file_argument]);
        if (!input) throw std::runtime_error("无法打开建树输入");
        std::string text;
        if (argc > file_argument + 1) text = argv[file_argument + 1];
        else if (!std::getline(std::cin, text)) throw std::runtime_error("缺少待编码文本");
        display(frequency_file ? read_frequencies(input) : count_letters(input), text);
    } catch (const std::exception& error) {
        std::cerr << "错误：" << error.what() << '\n';
        return 1;
    }
}
