#include "../../mystl/matrix_graph.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

using Graph = mystl::MatrixGraph;
using Vertex = Graph::Vertex;

struct Place {
    std::string id;
    std::string name;
};

class Campus {
    mystl::Vector<Place> places_;
    Graph roads_;

    Vertex find(const std::string& id) const {
        for (Vertex v = 0; v < places_.size(); ++v) {
            if (places_[v].id == id) return v;
        }
        return places_.size();
    }

    Vertex vertex(const std::string& id) const {
        const auto v = find(id);
        if (v == places_.size()) throw std::runtime_error("无效地点编号 " + id);
        return v;
    }

    static std::size_t count(std::istream& input, const char* field, bool allow_zero) {
        long long value;
        if (!(input >> value) || value < (allow_zero ? 0 : 1)) {
            throw std::runtime_error(std::string("无效的") + field);
        }
        return static_cast<std::size_t>(value);
    }

    Campus(std::istream& input, std::size_t order, std::size_t edges) : roads_(order) {
        places_.reserve(order);
        for (Vertex v = 0; v < order; ++v) {
            Place place;
            if (!(input >> place.id >> place.name) ||
                place.id.find_first_not_of("0123456789") != std::string::npos ||
                find(place.id) != places_.size()) {
                throw std::runtime_error("地点记录缺失、编号无效或重复");
            }
            places_.push_back(std::move(place));
        }
        for (std::size_t i = 0; i < edges; ++i) {
            std::string from, to;
            int meters;
            if (!(input >> from >> to >> meters)) throw std::runtime_error("道路记录缺失或无效");
            roads_.add_road(vertex(from), vertex(to), meters);
        }
        std::string extra;
        if (input >> extra || input.bad()) throw std::runtime_error("地图含多余记录或读取失败");
    }

public:
    static Campus load(std::istream& input) {
        const auto order = count(input, "地点数", false);
        const auto edges = count(input, "道路数", true);
        return Campus(input, order, edges);
    }

    void query(const std::string& mode, const std::string& from, const std::string& to,
               const std::string& via) const {
        const auto start = vertex(from);
        const auto goal = vertex(to);
        Graph::Route route;
        if (!via.empty()) {
            const auto stop = vertex(via);
            route = roads_.dijkstra(start, stop);
            auto tail = roads_.dijkstra(stop, goal);
            if (route.reachable() && tail.reachable()) {
                for (Vertex i = 1; i < tail.vertices.size(); ++i) {
                    route.vertices.push_back(tail.vertices[i]);
                }
                route.distance += tail.distance;
            } else {
                route.vertices.clear();
            }
        } else {
            route = mode == "bfs" ? roads_.bfs(start, goal) : roads_.dijkstra(start, goal);
        }

        if (!route.reachable()) {
            std::cout << "终点不可达\n";
            return;
        }
        bool first = true;
        for (Vertex v : route.vertices) {
            if (!first) std::cout << " → ";
            std::cout << places_[v].id << ' ' << places_[v].name;
            first = false;
        }
        std::cout << '\n' << route.vertices.size() - 1 << " 段、" << route.distance << " 米\n";
    }

    void command(const std::string& line) {
        std::istringstream words(line);
        std::string mode, from, to, via, extra;
        if (!(words >> mode)) return;
        if (!(words >> from >> to)) throw std::runtime_error("请输入命令和两个地点编号");
        words >> via;
        if ((words >> extra) || (!via.empty() && mode != "distance")) {
            throw std::runtime_error("仅 distance 支持一个可选经停点");
        }
        if (mode == "close" || mode == "open") {
            roads_.set_open(vertex(from), vertex(to), mode == "open");
            std::cout << (mode == "open" ? "已恢复 " : "已封闭 ") << from << "—" << to << '\n';
        } else if (mode == "bfs" || mode == "distance") {
            query(mode, from, to, via);
        } else {
            throw std::runtime_error("未知命令。可用命令：bfs、distance、close、open");
        }
    }
};

void run_command(Campus& campus, const std::string& line) {
    try {
        campus.command(line);
    } catch (const std::exception& error) {
        std::cout << "错误：" << error.what() << '\n';
    }
}

void demo() {
    std::ifstream map("exp/exp3/data/campus_map.txt");
    std::istringstream built_in(
        "6 5\n01 校门\n02 教学楼\n06 广场\n08 图书馆\n09 运动场\n15 独立地点\n"
        "01 06 100\n06 08 200\n01 02 60\n02 09 70\n09 08 80\n");
    const bool use_course_map = static_cast<bool>(map);
    auto campus = Campus::load(use_course_map ? map : static_cast<std::istream&>(built_in));
    std::cout << (use_course_map ? "课程示例路网\n" : "内置小路网\n");
    const std::string closed = use_course_map ? "09 30" : "09 08";
    const std::string commands[] = {"bfs 01 08", "distance 01 08", "distance 01 08 02",
                                    "close " + closed, "distance 01 08", "distance 08 01",
                                    "open " + closed, "distance 01 08", "distance 02 02",
                                    "distance 01 99"};
    for (const auto& line : commands) {
        std::cout << "> " << line << '\n';
        run_command(campus, line);
    }
    std::ifstream unreachable("exp/exp3/data/campus_map_unreachable.txt");
    std::cout << "> distance 01 15（不可达测试）\n";
    if (unreachable) {
        auto isolated = Campus::load(unreachable);
        run_command(isolated, "distance 01 15");
    } else if (!use_course_map) {
        run_command(campus, "distance 01 15");
    } else {
        std::cout << "未找到课程不可达测试地图\n";
    }
}

}

int main(int argc, char* argv[]) {
    try {
        if (argc == 1 || (argc == 2 && std::string(argv[1]) == "--demo")) {
            demo();
            return 0;
        }
        if (argc != 2) throw std::runtime_error("用法：exp3 [--demo|地图文件]");
        std::ifstream map(argv[1]);
        if (!map) throw std::runtime_error("无法打开地图文件");
        auto campus = Campus::load(map);
        for (std::string line; std::getline(std::cin, line);) run_command(campus, line);
        if (std::cin.bad()) throw std::runtime_error("读取命令失败");
    } catch (const std::exception& error) {
        std::cerr << "错误：" << error.what() << '\n';
        return 1;
    }
}
