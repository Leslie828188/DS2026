#include "../../mystl/sort.hpp"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

using Clock = std::chrono::steady_clock;

struct Reading {
    std::size_t id;
    int station;
    std::int64_t error;
};

using Readings = mystl::Vector<Reading>;

std::uint64_t magnitude(std::int64_t x) {
    if (x >= 0) return static_cast<std::uint64_t>(x);
    return static_cast<std::uint64_t>(-(x + 1)) + 1;
}

struct ByMagnitude {
    bool operator()(const Reading& a, const Reading& b) const {
        return magnitude(a.error) < magnitude(b.error);
    }
};

struct Data {
    Readings input;
    Readings by_id;
};

Data read(std::istream& input) {
    long long n;
    if (!(input >> n) || n < 0) throw std::runtime_error("表头记录数无效");
    const auto count = static_cast<std::size_t>(n);
    Data data{{}, Readings(count)};
    data.input.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        Reading row{};
        if (!(input >> row.id >> row.station >> row.error) || row.id < 1 || row.id > count ||
            row.station < 1 || row.station > 64 || data.by_id[row.id - 1].id != 0) {
            throw std::runtime_error("第 " + std::to_string(i + 1) + " 条记录缺失、重复或超出范围");
        }
        data.input.push_back(row);
        data.by_id[row.id - 1] = row;
    }
    std::string extra;
    if (input >> extra || input.bad()) throw std::runtime_error("多余记录或读取失败");
    return data;
}

Data read_file(const std::string& name) {
    std::ifstream input(name);
    if (!input) throw std::runtime_error("无法打开 " + name);
    return read(input);
}

void verify(const Readings& sorted, const Readings& by_id) {
    if (sorted.size() != by_id.size()) throw std::logic_error("排序后条数改变");
    mystl::Vector<bool> seen(sorted.size(), false);
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        const auto& row = sorted[i];
        if (row.id < 1 || row.id > seen.size() || seen[row.id - 1] ||
            row.station != by_id[row.id - 1].station || row.error != by_id[row.id - 1].error ||
            (i != 0 && ByMagnitude{}(row, sorted[i - 1]))) {
            throw std::logic_error("排序后顺序或记录完整性校验失败");
        }
        seen[row.id - 1] = true;
    }
}

void summary(const Readings& rows) {
    if (rows.empty()) {
        std::cout << "N=0 P50=NA P95=NA P99=NA MAX=NA OUT=0\n";
        return;
    }
    const auto rank = [&rows](std::size_t p) {
        const auto n = rows.size();
        const auto index = (n / 100) * p + ((n % 100) * p + 99) / 100 - 1;
        return magnitude(rows[index].error);
    };
    std::size_t outside = 0;
    for (const auto& row : rows) {
        if (magnitude(row.error) > 100) ++outside;
    }
    std::cout << "N=" << rows.size() << " P50=" << rank(50) << " P95=" << rank(95)
              << " P99=" << rank(99) << " MAX=" << magnitude(rows.back().error)
              << " OUT=" << outside << '\n';
}

using Sort = mystl::SortCounts (*)(Readings&, ByMagnitude);

struct Algorithm {
    const char* name;
    Sort sort;
};

const Algorithm algorithms[] = {
    {"shell", mystl::shell_sort<Reading, ByMagnitude>},
    {"quick", mystl::quick_sort<Reading, ByMagnitude>},
    {"merge", mystl::merge_sort<Reading, ByMagnitude>},
    {"heap", mystl::heap_sort<Reading, ByMagnitude>},
    {"insert", mystl::insertion_sort<Reading, ByMagnitude>},
};

const Algorithm& choose(const std::string& name) {
    for (const auto& algorithm : algorithms) {
        if (name == algorithm.name) return algorithm;
    }
    throw std::runtime_error("算法应为 shell、quick、merge、heap 或 insert");
}

void bench_one(const Data& data, const Algorithm& algorithm, const char* arrangement) {
    constexpr std::size_t rounds = 3;
    mystl::Vector<double> milliseconds;
    mystl::SortCounts counts;
    for (std::size_t round = 0; round < rounds; ++round) {
        auto copy = data.input;
        const auto start = Clock::now();
        const auto current = algorithm.sort(copy, ByMagnitude{});
        const auto stop = Clock::now();
        milliseconds.push_back(std::chrono::duration<double, std::milli>(stop - start).count());
        verify(copy, data.by_id);
        if (round == 0) counts = current;
        else if (current.comparisons != counts.comparisons || current.moves != counts.moves) {
            throw std::logic_error("同一输入的操作计数不同");
        }
    }
    mystl::insertion_sort(milliseconds, [](double a, double b) { return a < b; });
    std::cout << data.input.size() << '\t' << arrangement << '\t' << algorithm.name << '\t'
              << counts.comparisons << '\t' << counts.moves << '\t'
              << std::fixed << std::setprecision(3) << milliseconds[rounds / 2] << '\n';
}

void run_benchmarks(const std::string& folder) {
    const int sizes[] = {10000, 100000, 1000000};
    const char* arrangements[] = {"random", "nearly_sorted", "by_station"};
    std::cout << "n\tarrangement\talgorithm\tcomparisons\tmoves\tmedian_ms\n";
    for (const int size : sizes) {
        for (const auto* arrangement : arrangements) {
            const auto path = std::filesystem::path(folder) /
                              (std::string(arrangement) + '_' + std::to_string(size) + ".txt");
            const auto data = read_file(path.string());
            if (data.input.size() != static_cast<std::size_t>(size)) {
                throw std::runtime_error("基准文件记录数与文件名不符");
            }
            for (const auto& algorithm : algorithms) {
                if (size != 10000 && std::string(algorithm.name) == "insert") continue;
                bench_one(data, algorithm, arrangement);
            }
            auto sorted = data.input;
            mystl::quick_sort(sorted, ByMagnitude{});
            summary(sorted);
        }
    }
}

void demo() {
    Readings rows;
    const std::int64_t errors[] = {8, -1, 7, -2, 6, -3, 5, -4};
    for (const auto error : errors) {
        const auto i = rows.size();
        rows.push_back({i + 1, 1 + static_cast<int>(i % 2), error});
    }
    mystl::shell_sort(rows, ByMagnitude{}, [](std::size_t gap, const Readings& values) {
        std::cout << "增量 " << gap << "：";
        for (const auto& row : values) std::cout << ' ' << magnitude(row.error);
        std::cout << '\n';
    });
    summary(rows);
}

void write_sorted(const std::string& input_path, const std::string& output_path,
                  const Readings& rows) {
    if (std::filesystem::exists(output_path) &&
        std::filesystem::equivalent(input_path, output_path)) {
        throw std::runtime_error("输出路径与输入文件相同");
    }
    std::ofstream output(output_path);
    if (!output) throw std::runtime_error("无法创建排序清单");
    output << rows.size() << '\n';
    for (const auto& row : rows) output << row.id << ' ' << row.station << ' ' << row.error << '\n';
    output.close();
    if (!output) throw std::runtime_error("写入排序清单失败");
}

}

int main(int argc, char* argv[]) {
    try {
        if (argc == 1 || (argc == 2 && std::string(argv[1]) == "--demo")) {
            demo();
            return 0;
        }
        if (std::string(argv[1]) == "--benchmark" && argc <= 3) {
            run_benchmarks(argc == 3 ? argv[2] : "exp/exp4/data/benchmark");
            return 0;
        }
        if (std::string(argv[1]) == "sort" && argc == 5) {
            const auto& algorithm = choose(argv[2]);
            auto data = read_file(argv[3]);
            algorithm.sort(data.input, ByMagnitude{});
            verify(data.input, data.by_id);
            write_sorted(argv[3], argv[4], data.input);
            summary(data.input);
            return 0;
        }
        throw std::runtime_error("用法：exp4 [--demo|--benchmark [目录]|sort 算法 输入 输出]");
    } catch (const std::exception& error) {
        std::cerr << "错误：" << error.what() << '\n';
        return 1;
    }
}
