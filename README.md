# DS2026 算法与数据结构课程实验

使用 C++17。已用 Apple clang 21.0.0（arm64，macOS 27.0.1）编译和测试。各实验入口相互独立，均调用 `mystl/`，无第三方库依赖。

## 构建

在仓库根目录执行。可将 `c++` 替换成支持 C++17 的 `clang++` 或 `g++`。

```sh
mkdir -p build
for n in 1 2 3 4; do
  c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic "exp/exp$n/main.cpp" -o "build/exp$n" || exit 1
done
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic mystl/verify.cpp -o build/verify
./build/verify
```

四个内置演示可直接运行。每个程序也接受 `--demo`。

```sh
./build/exp1
./build/exp2
./build/exp3
./build/exp4
```

## 数据与运行

在本地解压教师发放的示例压缩包，将其中的 `exp/` 合并到此仓库的 `exp/`。命令以下列路径为例，数据、运行输出与构建产物保留在本地。

| 实验 | 数据路径 | 运行方式 |
| --- | --- | --- |
| [一 表达式计算器](exp/exp1/report.pdf) | `exp/exp1/data/expressions.txt` | 文件逐行输入，或用 `-` 从标准输入逐行读取 |
| [二 Huffman 文本编解码](exp/exp2/report.pdf) | `exp/exp2/data/training_letters.txt`、`tiny_aaabbc.txt` 和 `avalon_frequencies.txt` | 可将待编码文本作为单个参数传入，也可在标准输入读一行。使用 `--freq` 从频数表建树 |
| [三 中国计量大学校园导航](exp/exp3/report.pdf) | `exp/exp3/data/campus_map.txt` 和 `campus_map_unreachable.txt` | 传地图路径，每行输入一条查询、封路或恢复命令 |
| [四 百万条计量检测记录排序](exp/exp4/report.pdf) | `exp/exp4/data/readings_demo.txt` 和 `exp/exp4/data/benchmark/` | 以 `--benchmark` 跑九份基准，使用 `sort` 导出单份完整排序清单 |

```sh
./build/exp1 exp/exp1/data/expressions.txt
printf '%s\n' '8 / 4 / 2' '2 * -(3 + 4)' | ./build/exp1 -

./build/exp2 exp/exp2/data/tiny_aaabbc.txt aaabbc
printf '%s\n' 'A library!' | ./build/exp2 exp/exp2/data/training_letters.txt
./build/exp2 --freq exp/exp2/data/avalon_frequencies.txt 'Dream!'

./build/exp3 exp/exp3/data/campus_map.txt <<'ROUTES'
bfs 01 08
distance 01 08
distance 01 08 02
close 09 30
distance 01 08
distance 08 01
open 09 30
distance 01 08
distance 02 02
distance 01 99
ROUTES
printf '%s\n' 'distance 01 15' | ./build/exp3 exp/exp3/data/campus_map_unreachable.txt

./build/exp4 --benchmark
./build/exp4 sort shell exp/exp4/data/readings_demo.txt build/sorted_demo.txt
./build/exp4 sort quick exp/exp4/data/benchmark/random_1000000.txt build/sorted_1000000.txt
```

实验三的命令使用地图中的完整编号，例如 `01`。只有 `distance` 支持经停点。文件模式的命令读至标准输入结束，交互时可用 Ctrl-D 结束。

实验四的 `sort` 可选 `shell`、`quick`、`merge`、`heap` 或 `insert`，输出文件保留条数、编号、工位及带符号误差。基准模式的可选参数是基准数据目录，例如 `./build/exp4 --benchmark ./备用目录`。每组从同一输入的副本起跑，计时三次取中位数。比较次数统计关键字比较，搬移次数统计记录复制到临时变量或写入记录槽位（一次交换计三次）。读文件、复制输入、校验和打印在计时区间之外。

## 自编库与验证

| 模块 | 结构与算法 |
| --- | --- |
| [vector.hpp](mystl/vector.hpp) | 动态向量、容量扩展、复制与移动 |
| [linear.hpp](mystl/linear.hpp) | 双向链表、栈、队列、按字节存储的位图 |
| [binary_tree.hpp](mystl/binary_tree.hpp) | 二叉树结点、子树所有权、中序遍历 |
| [matrix_graph.hpp](mystl/matrix_graph.hpp) | 双向加权邻接矩阵、道路状态、BFS、Dijkstra、前驱还原 |
| [search_tree.hpp](mystl/search_tree.hpp) | BST、AVL 和伸展树，支持查询、插入和删除 |
| [red_black_tree.hpp](mystl/red_black_tree.hpp) | 左倾红黑树，支持查询、插入和删除 |
| [b_tree.hpp](mystl/b_tree.hpp) | 最小度可配置的 B 树，支持查询、插入和删除 |
| [dictionary.hpp](mystl/dictionary.hpp) | 链地址散列表、跳表，支持查找、插入或更新和删除 |
| [priority_queue.hpp](mystl/priority_queue.hpp) | 完全二叉堆、支持合并的左式堆 |
| [sort.hpp](mystl/sort.hpp) | 直接插入、希尔、三路快排、归并和堆排序 |
| [verify.cpp](mystl/verify.cpp) | 对照标准库验证查询、插入、删除及排序，检查平衡树不变量和路径结果 |

`mystl/verify.cpp` 的断言需保留。也可以启用 AddressSanitizer 和 UndefinedBehaviorSanitizer 运行。

```sh
c++ -std=c++17 -O1 -g -fsanitize=address,undefined mystl/verify.cpp -o build/verify-san
./build/verify-san
```
