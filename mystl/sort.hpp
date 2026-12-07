#pragma once

#include "vector.hpp"

#include <cstdint>
#include <utility>

namespace mystl {

struct SortCounts {
    std::uint64_t comparisons = 0;
    std::uint64_t moves = 0;
};

namespace sort_detail {

template<class T, class Less>
class Recorder {
    Less less_;

public:
    SortCounts count;
    explicit Recorder(Less less) : less_(std::move(less)) {}

    bool less(const T& left, const T& right) {
        ++count.comparisons;
        return less_(left, right);
    }

    // Count each whole-record transfer, including transfers to local temporaries.
    T copy(const T& source) {
        ++count.moves;
        return source;
    }

    void assign(T& target, const T& source) {
        ++count.moves;
        target = source;
    }

    void exchange(T& left, T& right) {
        if (&left == &right) return;
        const T saved = copy(left);
        assign(left, right);
        assign(right, saved);
    }
};

template<class T, class Less>
void insertion_pass(Vector<T>& values, std::size_t gap, Recorder<T, Less>& record) {
    for (std::size_t i = gap; i < values.size(); ++i) {
        if (!record.less(values[i], values[i - gap])) continue;
        const auto key = record.copy(values[i]);
        auto hole = i;
        do {
            record.assign(values[hole], values[hole - gap]);
            hole -= gap;
        } while (hole >= gap && record.less(key, values[hole - gap]));
        record.assign(values[hole], key);
    }
}

template<class T, class Less>
const T& median(const T& a, const T& b, const T& c, Recorder<T, Less>& record) {
    if (record.less(a, b)) {
        if (record.less(b, c)) return b;
        return record.less(a, c) ? c : a;
    }
    if (record.less(a, c)) return a;
    return record.less(b, c) ? c : b;
}

template<class T, class Less>
void quick_range(Vector<T>& values, std::size_t first, std::size_t last,
                 Recorder<T, Less>& record) {
    while (last - first > 1) {
        const auto pivot = record.copy(median(values[first], values[first + (last - first) / 2],
                                              values[last - 1], record));
        auto low = first;
        auto scan = first;
        auto high = last;
        // [first, low) < pivot, [low, scan) == pivot, [high, last) > pivot.
        while (scan < high) {
            if (record.less(values[scan], pivot)) {
                record.exchange(values[low++], values[scan++]);
            } else if (record.less(pivot, values[scan])) {
                record.exchange(values[scan], values[--high]);
            } else {
                ++scan;
            }
        }
        if (low - first < last - high) {
            quick_range(values, first, low, record);
            first = high;
        } else {
            quick_range(values, high, last, record);
            last = low;
        }
    }
}

template<class T, class Less>
void merge_range(Vector<T>& values, Vector<T>& buffer, std::size_t first,
                 std::size_t last, Recorder<T, Less>& record) {
    if (last - first < 2) return;
    const auto middle = first + (last - first) / 2;
    merge_range(values, buffer, first, middle, record);
    merge_range(values, buffer, middle, last, record);
    if (!record.less(values[middle], values[middle - 1])) return;

    auto a = first;
    auto b = middle;
    for (auto i = first; i < last; ++i) {
        if (a < middle && (b == last || !record.less(values[b], values[a]))) {
            record.assign(buffer[i], values[a++]);
        } else {
            record.assign(buffer[i], values[b++]);
        }
    }
    for (auto i = first; i < last; ++i) record.assign(values[i], buffer[i]);
}

template<class T, class Less>
void sink(Vector<T>& values, std::size_t root, std::size_t end, Recorder<T, Less>& record) {
    while (root < end / 2) {
        auto child = 2 * root + 1;
        if (child + 1 < end && record.less(values[child], values[child + 1])) ++child;
        if (!record.less(values[root], values[child])) break;
        record.exchange(values[root], values[child]);
        root = child;
    }
}

}

template<class T, class Less>
SortCounts insertion_sort(Vector<T>& values, Less less) {
    sort_detail::Recorder<T, Less> record(less);
    sort_detail::insertion_pass(values, 1, record);
    return record.count;
}

template<class T, class Less, class Observe>
SortCounts shell_sort(Vector<T>& values, Less less, Observe observe) {
    sort_detail::Recorder<T, Less> record(less);
    std::size_t gap = 0;
    while (gap < values.size() / 2) gap = 2 * gap + 1;
    for (; gap > 0; gap /= 2) {
        sort_detail::insertion_pass(values, gap, record);
        observe(gap, values);
    }
    return record.count;
}

template<class T, class Less>
SortCounts shell_sort(Vector<T>& values, Less less) {
    return shell_sort(values, less, [](std::size_t, const Vector<T>&) {});
}

template<class T, class Less>
SortCounts quick_sort(Vector<T>& values, Less less) {
    sort_detail::Recorder<T, Less> record(less);
    sort_detail::quick_range(values, 0, values.size(), record);
    return record.count;
}

template<class T, class Less>
SortCounts merge_sort(Vector<T>& values, Less less) {
    sort_detail::Recorder<T, Less> record(less);
    Vector<T> buffer(values.size());
    sort_detail::merge_range(values, buffer, 0, values.size(), record);
    return record.count;
}

template<class T, class Less>
SortCounts heap_sort(Vector<T>& values, Less less) {
    sort_detail::Recorder<T, Less> record(less);
    for (auto parent = values.size() / 2; parent > 0;) {
        sort_detail::sink(values, --parent, values.size(), record);
    }
    for (auto end = values.size(); end > 1;) {
        record.exchange(values[0], values[--end]);
        sort_detail::sink(values, 0, end, record);
    }
    return record.count;
}

}
