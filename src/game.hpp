#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace hg {
using std::string;
using std::vector;
namespace fs = std::filesystem;
struct Edge {
    int a, b, equal;
};
struct Hint {
    int tile, reason;
};

struct Level {
    bool garden;
    int n;
    string clues, goal;
    vector<Edge> edges;
    vector<Hint> proof;
    int size() const { return n * n; }
    bool fixed(int i) const { return !garden && clues[i] != '0'; }
    string start() const { return garden ? string(size(), '0') : clues; }
    bool conflicts(int i, int j) const {
        return i / n == j / n || i % n == j % n || clues[i] == clues[j] ||
               (std::abs(i / n - j / n) <= 1 && std::abs(i % n - j % n) <= 1);
    }
    bool excluded(const string &b, int i) const {
        if (!garden || b[i] != '0')
            return false;
        for (int j = 0; j < size(); ++j)
            if (b[j] == '1' && conflicts(i, j))
                return true;
        return false;
    }
    bool filled(const string &b) const {
        return garden ? std::count(b.begin(), b.end(), '1') >= n : b.find('0') == string::npos;
    }
    bool solved(const string &b) const {
        for (int i = 0; i < size(); ++i)
            if ((garden && b[i] == '2' ? '0' : b[i]) != goal[i])
                return false;
        return true;
    }
    vector<bool> mistakes(const string &b, bool rules, bool answer) const {
        vector<bool> bad(size());
        if (answer)
            for (int i = 0; i < size(); ++i)
                bad[i] = b[i] != '0' && (garden ? (b[i] == '1') != (goal[i] == '1') : b[i] != goal[i]);
        if (!rules)
            return bad;
        if (garden) {
            for (int i = 0; i < size(); ++i)
                if (b[i] == '1')
                    for (int j = 0; j < i; ++j)
                        if (b[j] == '1' && conflicts(i, j))
                            bad[i] = bad[j] = true;
        } else {
            for (int line = 0; line < n; ++line)
                for (bool column : {true, false})
                    for (char t : {'1', '2'}) {
                        vector<int> cells;
                        for (int k = 0; k < n; ++k) {
                            int j = column ? k * n + line : line * n + k;
                            if (b[j] == t)
                                cells.push_back(j);
                        }
                        if (int(cells.size()) > n / 2)
                            for (int j : cells)
                                bad[j] = true;
                    }
            for (int i = 0; i < size() - n; ++i)
                if (i % n < n - 1 && b[i] != '0' && b[i] == b[i + 1] && b[i] == b[i + n] &&
                    b[i] == b[i + n + 1])
                    bad[i] = bad[i + 1] = bad[i + n] = bad[i + n + 1] = true;
        }
        for (auto [i, j, same] : edges) {
            if (b[i] != '0' && b[j] != '0' && (b[i] == b[j]) != same)
                bad[i] = bad[j] = true;
        }
        return bad;
    }
    Hint hint(const string &b) const {
        auto bad = mistakes(b, false, true);
        for (int i = 0; i < size(); ++i)
            if (bad[i])
                return {i, 0};
        for (auto h : proof)
            if (b[h.tile] != goal[h.tile])
                return h;
        return {-1, 0};
    }
};

inline vector<Level> loadLevels(const fs::path &path) {
    std::ifstream in(path);
    vector<Level> levels;
    for (int k = 0; k < 20; ++k) {
        Level l{};
        int e = 0, p = 0;
        if (!(in >> l.garden >> l.n >> l.clues >> l.goal >> e) || l.garden != (k >= 10) || l.n < 4 ||
            l.n > 9 || int(l.clues.size()) != l.size() || l.goal.size() != l.clues.size() || e < 0 ||
            e > l.size() || l.clues.find_first_not_of(l.garden ? "012345678" : "012") != string::npos)
            throw std::runtime_error("Invalid puzzle data");
        auto index = [&](int i) { return i >= 0 && i < l.size(); };
        l.edges.resize(e);
        for (auto &edge : l.edges)
            if (!(in >> edge.a >> edge.b >> edge.equal) || !index(edge.a) || !index(edge.b))
                throw std::runtime_error("Invalid edge");
        if (!(in >> p) || p < 1 || p > l.size())
            throw std::runtime_error("Invalid proof");
        l.proof.resize(p);
        for (auto &h : l.proof)
            if (!(in >> h.tile >> h.reason) || !index(h.tile) || h.reason < 1 || h.reason > 9)
                throw std::runtime_error("Invalid hint");
        levels.push_back(l);
    }
    return levels;
}

struct Run {
    vector<string> history;
    int step = 0, cursor = 0;
    double elapsed = 0, best = -1;
    bool active = false;
    const string &board() const { return history.at(step); }
    void reset(const Level &l) {
        history = {l.start()};
        step = 0;
        cursor = int(board().find('0'));
        elapsed = 0;
        active = true;
    }
    bool put(const Level &l, char t) {
        if (l.fixed(cursor))
            return false;
        string next = board();
        if (t == next[cursor])
            t = '0';
        if (next[cursor] == t)
            return false;
        next[cursor] = t;
        history.resize(++step);
        history.push_back(next);
        return true;
    }
    bool moveHistory(int d) {
        if (step + d < 0 || step + d >= int(history.size()))
            return false;
        auto &other = history[step + d];
        cursor = int(std::mismatch(other.begin(), other.end(), board().begin()).first - other.begin());
        step += d;
        return true;
    }
    void finish() {
        if (best < 0 || elapsed < best)
            best = elapsed;
        active = false;
    }
};
enum Option {
    Rules,
    Answer,
    AutoMark,
    Highlight,
    History,
    Hints,
    Timer,
    Limit,
    Rumble,
    Motion,
    Wrap,
    ShowKeys,
    Power,
    Music,
    Effects,
    Ambient,
    Options
};
struct Profile {
    std::array<int, Options> opt{1, 0, 0, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 5, 7, 4};
    std::array<Run, 20> runs;
    int last = -1;
    void setLast(int i) {
        last = i;
        if (i < 0)
            for (int j = 0; j < 20; ++j)
                if (runs[j].active)
                    last = j;
    }
    bool save(const fs::path &file) const {
        auto tmp = file.string() + ".tmp", backup = file.string() + ".bak";
        std::ofstream out(tmp);
        out << "HIENGOM1 " << last << '\n';
        for (int v : opt)
            out << v << " ";
        out << '\n';
        for (auto &r : runs) {
            out << r.best << " " << r.active << " ";
            if (r.active) {
                out << r.elapsed << " " << r.cursor << " " << r.step << " " << r.history.size() << " ";
                for (auto &b : r.history)
                    out << b << " ";
            }
            out << '\n';
        }
        out << "END\n";
        out.close();
        if (!out)
            return false;
        std::error_code ec;
        if (fs::exists(file, ec))
            fs::copy_file(file, backup, fs::copy_options::overwrite_existing, ec);
        if (ec)
            return false;
        fs::rename(tmp, file, ec);
        return !ec;
    }
    bool read(const fs::path &file, const vector<Level> &levels) {
        std::ifstream in(file);
        string magic;
        if (!(in >> magic >> last) || magic != "HIENGOM1" || last < -1 || last >= 20)
            return false;
        for (int i = 0; i < Options; ++i)
            if (!(in >> opt[i]) || opt[i] < 0 || opt[i] > (i >= Music ? 10 : 1))
                return false;
        for (int i = 0; i < 20; ++i) {
            auto &r = runs[i];
            if (!(in >> r.best >> r.active) || !std::isfinite(r.best))
                return false;
            if (!r.active)
                continue;
            int count;
            auto &l = levels[i];
            if (!(in >> r.elapsed >> r.cursor >> r.step >> count) || count <= 0 || count > 1000000 ||
                r.cursor < 0 || r.cursor >= l.size() || r.step < 0 || r.step >= count ||
                !std::isfinite(r.elapsed) || r.elapsed < 0)
                return false;
            for (int k = 0; k < count; ++k) {
                string b;
                if (!(in >> b) || int(b.size()) != l.size() ||
                    b.find_first_not_of("012") != string::npos)
                    return false;
                for (int j = 0; j < l.size(); ++j)
                    if (l.fixed(j) && b[j] != l.clues[j])
                        return false;
                if (k == 0 ? b != l.start() : r.history.back() == b)
                    return false;
                r.history.push_back(b);
            }
        }
        return (in >> magic) && magic == "END" && (last < 0 || runs[last].active);
    }
    bool load(const fs::path &file, const vector<Level> &levels) {
        for (auto p : {file, fs::path(file.string() + ".bak")}) {
            Profile next;
            if (next.read(p, levels)) {
                *this = std::move(next);
                if (p != file) {
                    std::error_code ec;
                    fs::copy_file(p, file, fs::copy_options::overwrite_existing, ec);
                }
                return true;
            }
        }
        return false;
    }
};
} // namespace hg
