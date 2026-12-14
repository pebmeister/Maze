#include <iostream>
#include <random>
#include <string_view>
#include <sstream>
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

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    std::vector<FrontierEdge> frontier;
    std::vector<std::vector<bool>> open_right;
    std::vector<std::vector<bool>> open_down;

public:
    Maze(int width, int height)
        :   width(width), height(height), 
            open_right(height, std::vector<bool>(width, false)),
            open_down(height, std::vector<bool>(width, false)) {
              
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
                    open_down[edge.from_r][edge.from_c] = true;
                } else if (edge.to_r == edge.from_r - 1) {
                    open_down[edge.to_r][edge.to_c] = true;
                } else if (edge.to_c == edge.from_c + 1) {
                    open_right[edge.from_r][edge.from_c] = true;
                } else if (edge.to_c == edge.from_c - 1) {
                    open_right[edge.to_r][edge.to_c] = true;
                }

                add_neighbors(edge.to_r, edge.to_c);
            }
        }
    }
    
    std::string Render() {
        
        const Glyphs g {"--", "|", "  ", " ", "  ", " S", " E", "+"};
        
        std::stringstream ss;
        ss.clear();
        
        // Top border with entrance opening at top-left cell (0, 0)
        ss << g.corner;
        for (int c = 0; c < width; ++c) {
            ss << (c == 0 ? g.open_h : g.h_wall);
            ss << g.corner;
        }
        ss << '\n';

        for (int r = 0; r < height; ++r) {
            // Passage row
            ss << g.v_wall;
            for (int c = 0; c < width; ++c) {
                if (r == 0 && c == 0) {
                    ss << g.start;
                } else if (r == height - 1 && c == width - 1) {
                    ss << g.goal;
                } else {
                    ss << g.cell;
                }

                if (c < width - 1) {
                    ss << (open_right[r][c] ? g.open_v : g.v_wall);
                } else {
                    // Exit opening on bottom-right outer wall
                    ss << ((r == height - 1) ? g.open_v : g.v_wall);
                }
            }
            ss << '\n';

            // Horizontal wall row below row r
            ss << g.corner;
            for (int c = 0; c < width; ++c) {
                ss << (open_down[r][c] ? g.open_h : g.h_wall);
                ss << g.corner;
            }
            ss << '\n';
        }
        
        return ss.str();
    }
};

int main(int argc, char* argv[]) {
    int width = 0;
    int height = 0;

    std::vector<std::string_view> pos_args;
    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        pos_args.push_back(arg);
    }

    if (pos_args.size() >= 2) {
        height = std::stoi(std::string(pos_args[0]));
        width = std::stoi(std::string(pos_args[1]));
    } else {
        std::cerr << "Usage: " << argv[0] << " <width> <height>\n";
        return 1;
    }

    Maze mz(width, height);
    auto maze = mz.Render();

    std::cout << maze << "\n";
    return 0;
}
