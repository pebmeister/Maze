#include <iostream>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

class Maze {
private:
    int rows;
    int cols;

    struct Glyphs {
        std::string_view h_wall;  // 2 cols wide
        std::string_view v_wall;  // 1 col wide
        std::string_view open_h;  // 2 cols wide
        std::string_view open_v;  // 1 col wide
        std::string_view cell;    // 2 cols wide
        std::string_view start;   // 2 cols wide
        std::string_view goal;    // 2 cols wide
        std::string_view path;    // 2 cols wide
        std::string_view corner;  // 1 col wide
    };

    struct FrontierEdge {
        int from_r;
        int from_c;
        int to_r;
        int to_c;
    };

    enum CellFlags {
        has_top   = 1 << 0,
        has_right = 1 << 1,
        has_down  = 1 << 2,
        has_left  = 1 << 3,
        is_start  = 1 << 4,
        is_goal   = 1 << 5,
        on_path   = 1 << 6
    };

    const int dr[4] = {-1, 0, 1, 0};
    const int dc[4] = {0, 1, 0, -1};
    const int wall_bit[4] = {has_top, has_right, has_down, has_left};

    std::vector<FrontierEdge> frontier;
    std::vector<std::vector<int>> cells;

    void clear_down(int row, int col) {
        cells[row][col] &= ~has_down;
        if (row + 1 < rows) {
            cells[row + 1][col] &= ~has_top;
        }
    }

    void clear_right(int row, int col) {
        cells[row][col] &= ~has_right;
        if (col + 1 < cols) {
            cells[row][col + 1] &= ~has_left;
        }
    }

    // Open a single outer wall face for a border cell so corners get one opening.
    void open_single_outer_wall(int r, int c) {
        if (r == 0) {
            cells[r][c] &= ~has_top;
        } else if (r == rows - 1) {
            cells[r][c] &= ~has_down;
        } else if (c == 0) {
            cells[r][c] &= ~has_left;
        } else if (c == cols - 1) {
            cells[r][c] &= ~has_right;
        }
    }

    void clear_path() {
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                cells[r][c] &= ~on_path;
            }
        }
    }

public:
    Maze(int rows, int cols)
        : rows(rows),
          cols(cols),
          cells(rows, std::vector<int>(cols, has_top | has_right | has_down | has_left)) {
        std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));

        auto add_neighbors = [&](int r, int c) {
            for (int i = 0; i < 4; ++i) {
                int nr = r + dr[i];
                int nc = c + dc[i];
                if (nr >= 0 && nr < rows && nc >= 0 && nc < cols && !visited[nr][nc]) {
                    frontier.push_back({r, c, nr, nc});
                }
            }
        };

        std::random_device rd;
        std::mt19937 rng(rd());

        std::uniform_int_distribution<int> row_dist(0, rows - 1);
        std::uniform_int_distribution<int> col_dist(0, cols - 1);
        int seed_r = row_dist(rng);
        int seed_c = col_dist(rng);

        visited[seed_r][seed_c] = true;
        add_neighbors(seed_r, seed_c);

        while (!frontier.empty()) {
            std::uniform_int_distribution<std::size_t> dist(0, frontier.size() - 1);
            std::size_t idx = dist(rng);
            FrontierEdge edge = frontier[idx];

            frontier[idx] = frontier.back();
            frontier.pop_back();

            if (!visited[edge.to_r][edge.to_c]) {
                visited[edge.to_r][edge.to_c] = true;

                if (edge.to_r == edge.from_r + 1) {
                    clear_down(edge.from_r, edge.from_c);
                } else if (edge.to_r == edge.from_r - 1) {
                    clear_down(edge.to_r, edge.to_c);
                } else if (edge.to_c == edge.from_c + 1) {
                    clear_right(edge.from_r, edge.from_c);
                } else if (edge.to_c == edge.from_c - 1) {
                    clear_right(edge.to_r, edge.to_c);
                }

                add_neighbors(edge.to_r, edge.to_c);
            }
        }
    }

    bool SetStartAndGoal(int start_r, int start_c, int goal_r, int goal_c) {
        if (start_r < 0 || start_r >= rows || start_c < 0 || start_c >= cols ||
            goal_r < 0 || goal_r >= rows || goal_c < 0 || goal_c >= cols) {
            return false;
        }

        cells[start_r][start_c] |= is_start;
        open_single_outer_wall(start_r, start_c);

        cells[goal_r][goal_c] |= is_goal;
        open_single_outer_wall(goal_r, goal_c);

        return true;
    }

    bool Solve() {
        clear_path();

        const int total = rows * cols;
        int start_idx = -1;
        int goal_idx = -1;

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                int idx = r * cols + c;
                if (cells[r][c] & is_start) {
                    start_idx = idx;
                }
                if (cells[r][c] & is_goal) {
                    goal_idx = idx;
                }
            }
        }

        if (start_idx < 0 || goal_idx < 0) {
            return false;
        }

        if (start_idx == goal_idx) {
            return true;
        }

        std::vector<int> parent(total, -1);
        std::vector<bool> seen(total, false);
        std::queue<int> q;

        seen[start_idx] = true;
        q.push(start_idx);

        bool found = false;
        while (!q.empty()) {
            int curr = q.front();
            q.pop();

            if (curr == goal_idx) {
                found = true;
                break;
            }

            int r = curr / cols;
            int c = curr % cols;

            for (int d = 0; d < 4; ++d) {
                if ((cells[r][c] & wall_bit[d]) != 0) {
                    continue;
                }
                int nr = r + dr[d];
                int nc = c + dc[d];
                if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) {
                    continue;
                }
                int next_idx = nr * cols + nc;
                if (!seen[next_idx]) {
                    seen[next_idx] = true;
                    parent[next_idx] = curr;
                    q.push(next_idx);
                }
            }
        }

        if (!found) {
            return false;
        }

        for (int curr = parent[goal_idx]; curr != -1 && curr != start_idx; curr = parent[curr]) {
            int r = curr / cols;
            int c = curr % cols;
            cells[r][c] |= on_path;
        }

        return true;
    }

    std::string Render() const {
        const Glyphs g{"--", "|", "  ", " ", "  ", " S", " E", " *", "+"};
        std::ostringstream ss;

        // Top border row
        ss << g.corner;
        for (int c = 0; c < cols; ++c) {
            ss << ((cells[0][c] & has_top) ? g.h_wall : g.open_h);
            ss << g.corner;
        }
        ss << '\n';

        for (int r = 0; r < rows; ++r) {
            // Passage row
            ss << ((cells[r][0] & has_left) ? g.v_wall : g.open_v);
            for (int c = 0; c < cols; ++c) {
                int state = cells[r][c];
                if (state & is_start) {
                    ss << g.start;
                } else if (state & is_goal) {
                    ss << g.goal;
                } else if (state & on_path) {
                    ss << g.path;
                } else {
                    ss << g.cell;
                }

                ss << ((state & has_right) ? g.v_wall : g.open_v);
            }
            ss << '\n';

            // Horizontal wall row below row r
            ss << g.corner;
            for (int c = 0; c < cols; ++c) {
                ss << ((cells[r][c] & has_down) ? g.h_wall : g.open_h);
                ss << g.corner;
            }
            ss << '\n';
        }

        return ss.str();
    }
};

int main(int argc, char* argv[]) {
    bool solve = false;
    std::vector<std::string_view> args;
    args.reserve(argc > 0 ? static_cast<std::size_t>(argc - 1) : 0);
    for (int i = 1; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }

    int cnt = 0;
    int rows = 10;
    int cols = 10;
    int start_r = 0;
    int start_c = 0;
    int goal_r = rows - 1;
    int goal_c = cols - 1;

    for (const auto& arg : args) {
        if (arg == "-s") {
            solve = true;
            continue;
        }
        if (arg == "-h") {
        std::cerr << "Usage: " << argv[0]
                  << " [rows] [cols] [start_row] [start_col] [goal_row] [goal_col] [-s]\n";
            return 1;
        }
        switch (cnt++) {
            case 0:
                rows = std::stoi(std::string(arg));
                goal_r = rows - 1;
                break;
            case 1:
                cols = std::stoi(std::string(arg));
                goal_c = cols - 1;
                break;
            case 2:
                start_r = std::stoi(std::string(arg));
                break;
            case 3:
                start_c = std::stoi(std::string(arg));
                break;
            case 4:
                goal_r = std::stoi(std::string(arg));  
                break;
            case 5:
                goal_c = std::stoi(std::string(arg));
                break;
            default:
                std::cerr << "Unknown argument.\n";
                break;
        }
    }   

    if (cols <= 0 || rows <= 0) {
        std::cerr << "rows and cols must be positive integers.\n";
        return 1;
    }

    if (start_r < 0 || start_c < 0 || goal_r < 0 || goal_c < 0) {
        std::cerr << "Start and goal coordinates must be non-negative integers.\n";
        return 1;
    }

    Maze mz(rows, cols);
    if (!mz.SetStartAndGoal(start_r, start_c, goal_r, goal_c)) {
        std::cerr << "Start or goal coordinates are outside the maze bounds ("
                  << rows << "x" << cols << ").\n";
        return 1;
    }
    std::cout << mz.Render() << "\n";
    if (solve) {
        if (mz.Solve()) {
            std::cout << "\n\n" << mz.Render() << '\n';
        } else {
            std::cout << "No solution exists.\n";
        }
    }   
    return 0;
}