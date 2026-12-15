#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

class Maze {
private:
    int width;
    int height;

    struct Glyphs {
        std::string_view h_wall;  // 2 cols wide
        std::string_view v_wall;  // 1 col wide
        std::string_view open_h;  // 2 cols wide
        std::string_view open_v;  // 1 col wide
        std::string_view cell;    // 2 cols wide
        std::string_view start;   // 2 cols wide
        std::string_view goal;    // 2 cols wide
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
        is_goal   = 1 << 5
    };

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    std::vector<FrontierEdge> frontier;
    std::vector<std::vector<int>> cells;

    void clear_down(int row, int col) {
        cells[row][col] &= ~has_down;
        if (row + 1 < height) {
            cells[row + 1][col] &= ~has_top;
        }
    }

    void clear_right(int row, int col) {
        cells[row][col] &= ~has_right;
        if (col + 1 < width) {
            cells[row][col + 1] &= ~has_left;
        }
    }

    void reset_outer_walls() {
        for (int c = 0; c < width; ++c) {
            cells[0][c] |= has_top;
            cells[height - 1][c] |= has_down;
        }
        for (int r = 0; r < height; ++r) {
            cells[r][0] |= has_left;
            cells[r][width - 1] |= has_right;
        }
    }

    // Open a single outer wall face for a border cell so corners get one opening.
    void open_single_outer_wall(int r, int c) {
        if (r == 0) {
            cells[r][c] &= ~has_top;
        } else if (r == height - 1) {
            cells[r][c] &= ~has_down;
        } else if (c == 0) {
            cells[r][c] &= ~has_left;
        } else if (c == width - 1) {
            cells[r][c] &= ~has_right;
        }
    }

public:
    Maze(int width, int height)
        : width(width),
          height(height),
          cells(height, std::vector<int>(width, has_top | has_right | has_down | has_left)) {
        std::vector<std::vector<bool>> visited(height, std::vector<bool>(width, false));

        auto add_neighbors = [&](int r, int c) {
            for (int i = 0; i < 4; ++i) {
                int nr = r + dr[i];
                int nc = c + dc[i];
                if (nr >= 0 && nr < height && nc >= 0 && nc < width && !visited[nr][nc]) {
                    frontier.push_back({r, c, nr, nc});
                }
            }
        };

        std::random_device rd;
        std::mt19937 rng(rd());

        visited[0][0] = true;
        add_neighbors(0, 0);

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

        SetStartAndGoal(0, 0, height - 1, width - 1);
    }

    bool SetStartAndGoal(int start_r, int start_c, int goal_r, int goal_c) {
        if (start_r < 0 || start_r >= height || start_c < 0 || start_c >= width ||
            goal_r < 0 || goal_r >= height || goal_c < 0 || goal_c >= width) {
            return false;
        }

        for (int r = 0; r < height; ++r) {
            for (int c = 0; c < width; ++c) {
                cells[r][c] &= ~(is_start | is_goal);
            }
        }
        reset_outer_walls();

        cells[start_r][start_c] |= is_start;
        open_single_outer_wall(start_r, start_c);

        cells[goal_r][goal_c] |= is_goal;
        open_single_outer_wall(goal_r, goal_c);

        return true;
    }

    std::string Render() const {
        const Glyphs g{"--", "|", "  ", " ", "  ", " S", " E", "+"};
        std::ostringstream ss;

        // Top border row
        ss << g.corner;
        for (int c = 0; c < width; ++c) {
            ss << ((cells[0][c] & has_top) ? g.h_wall : g.open_h);
            ss << g.corner;
        }
        ss << '\n';

        for (int r = 0; r < height; ++r) {
            // Passage row
            ss << ((cells[r][0] & has_left) ? g.v_wall : g.open_v);
            for (int c = 0; c < width; ++c) {
                int state = cells[r][c];
                if (state & is_start) {
                    ss << g.start;
                } else if (state & is_goal) {
                    ss << g.goal;
                } else {
                    ss << g.cell;
                }

                ss << ((state & has_right) ? g.v_wall : g.open_v);
            }
            ss << '\n';

            // Horizontal wall row below row r
            ss << g.corner;
            for (int c = 0; c < width; ++c) {
                ss << ((cells[r][c] & has_down) ? g.h_wall : g.open_h);
                ss << g.corner;
            }
            ss << '\n';
        }

        return ss.str();
    }
};

int main(int argc, char* argv[]) {
    std::vector<std::string_view> args;
    args.reserve(argc > 0 ? static_cast<std::size_t>(argc - 1) : 0);
    for (int i = 1; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }

    if (args.size() != 2 && args.size() != 6) {
        std::cerr << "Usage: " << argv[0]
                  << " <width> <height> [<start_row> <start_col> <goal_row> <goal_col>]\n";
        return 1;
    }

    int width = std::stoi(std::string(args[0]));
    int height = std::stoi(std::string(args[1]));
    
    if (width <= 0 || height <= 0) {
        std::cerr << "Width and height must be positive integers.\n";
        return 1;
    }

    int start_r = 0;
    int start_c = 0;
    int goal_r = height - 1;
    int goal_c = width - 1;

    if (args.size() == 6) {
        start_r = std::stoi(std::string(args[2]));
        start_c = std::stoi(std::string(args[3]));
        goal_r = std::stoi(std::string(args[4]));
        goal_c = std::stoi(std::string(args[5]));  
        if (start_r < 0 || start_c < 0 || goal_r < 0 || goal_c < 0) {
            std::cerr << "Start and goal coordinates must be non-negative integers.\n";
            return 1;
        }
    }

    Maze mz(width, height);
    if (!mz.SetStartAndGoal(start_r, start_c, goal_r, goal_c)) {
        std::cerr << "Start or goal coordinates are outside the maze bounds ("
                  << width << "x" << height << ").\n";
        return 1;
    }

    std::cout << mz.Render() << '\n';
    return 0;
}
