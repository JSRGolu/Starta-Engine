#include "Outline.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <tuple>
namespace farmhouse {
namespace {
const std::vector<Point> original{{0, 0}, {10, 0}, {10, 4}, {8, 4}, {8, 7}, {6, 7},
                                  {6, 4}, {4, 4},  {4, 6},  {2, 6}, {2, 4}, {0, 4}};
constexpr std::array<Point, 4> axis{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};
int turn(int a, int b) { return (b - a + 4) % 4 == 1 ? 1 : -1; }
using Path = std::vector<int>;
using Key = std::tuple<int, int, int>;
double orient(Point a, Point b, Point c) {
    return (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);
}
bool intersects(Point a, Point b, Point c, Point d) {
    auto overlap = [](double x, double y, double u, double v) {
        return std::max(std::min(x, y), std::min(u, v)) <=
               std::min(std::max(x, y), std::max(u, v)) + 1e-8;
    };
    return overlap(a.x, b.x, c.x, d.x) && overlap(a.z, b.z, c.z, d.z) &&
           orient(a, b, c) * orient(a, b, d) <= 1e-8 && orient(c, d, a) * orient(c, d, b) <= 1e-8;
}
} // namespace
std::vector<Point> generateOutline(std::mt19937 &rng) {
    Path edges;
    std::array<std::vector<double>, 4> lengths;
    for (size_t i = 0; i < original.size(); ++i) {
        auto a = original[i], b = original[(i + 1) % original.size()];
        int d = b.x > a.x ? 0 : b.z > a.z ? 1 : b.x < a.x ? 2 : 3;
        edges.push_back(d);
        lengths[d].push_back(std::hypot(b.x - a.x, b.z - a.z));
    }
    std::array<Path, 4> successors;
    for (size_t i = 0; i < edges.size(); ++i) {
        auto &s = successors[edges[i]];
        int next = edges[(i + 1) % edges.size()];
        if (std::find(s.begin(), s.end(), next) == s.end())
            s.push_back(next);
    }
    std::map<Key, std::vector<Path>> rules;
    auto learn = [&](auto &&self, Path path, int winding) -> void {
        if (path.size() > 1)
            rules[{path.front(), path.back(), winding}].push_back(path);
        if (path.size() == 7)
            return;
        for (int d : successors[path.back()]) {
            auto next = path;
            next.push_back(d);
            self(self, next, winding + turn(path.back(), d));
        }
    };
    for (int d = 0; d < 4; ++d)
        learn(learn, {d}, 0);
    auto best = original;
    int applied = 0;
    for (int attempt = 0; attempt < 180 && applied < 4; ++attempt) {
        std::rotate(edges.begin(), edges.begin() + rng() % edges.size(), edges.end());
        size_t n = 2 + rng() % std::min<size_t>(6, edges.size() - 1);
        int winding = 0;
        for (size_t i = 1; i < n; ++i)
            winding += turn(edges[i - 1], edges[i]);
        auto &opts = rules[{edges[0], edges[n - 1], winding}];
        if (opts.empty())
            continue;
        auto proposal = opts[rng() % opts.size()];
        if (std::equal(proposal.begin(), proposal.end(), edges.begin(), edges.begin() + n))
            continue;
        proposal.insert(proposal.end(), edges.begin() + n, edges.end());
        if (proposal.size() > 64 || proposal.size() < 4)
            continue;
        std::vector<double> sizes;
        Point gap{};
        int horizontal = 0;
        for (int d : proposal) {
            double l = lengths[d][rng() % lengths[d].size()] *
                       (.8 + .4 * std::generate_canonical<double, 32>(rng));
            sizes.push_back(l);
            gap.x += l * axis[d].x;
            gap.z += l * axis[d].z;
            horizontal += d % 2 == 0;
        }
        // Project lengths onto the two closure constraints, preserving the connector directions.
        std::vector<Point> points;
        Point p{};
        bool valid = true;
        double area = 0;
        for (size_t i = 0; i < proposal.size(); ++i) {
            auto v = axis[proposal[i]];
            double l = sizes[i] - (v.x ? v.x * gap.x / horizontal
                                       : v.z * gap.z / (proposal.size() - horizontal));
            if (l < .55) {
                valid = false;
                break;
            }
            points.push_back(p);
            Point q{p.x + l * v.x, p.z + l * v.z};
            area += p.x * q.z - q.x * p.z;
            p = q;
        }
        if (!valid || area < 14)
            continue;
        for (size_t i = 0; i < points.size() && valid; ++i)
            for (size_t j = i + 2; j < points.size(); ++j) {
                if (i == 0 && j + 1 == points.size())
                    continue;
                if (intersects(points[i], points[(i + 1) % points.size()], points[j],
                               points[(j + 1) % points.size()])) {
                    valid = false;
                    break;
                }
            }
        if (valid) {
            best = points;
            edges = proposal;
            ++applied;
        }
    }
    return best;
}
} // namespace farmhouse
