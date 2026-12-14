// Uses the vendored nlohmann/json single header (MIT, see vendor/).
// See docs/PROTOCOL.md for the full protocol.
#include <iostream>
#include <climits>
#include <algorithm>
#include <string>
#include <vector>
#include "vendor/nlohmann/json.hpp"
#include <array>

using json = nlohmann::json;
using namespace std;

struct TileSet {
    vector<string> tiles;
    int score;
    int size;
};

struct Play {
    vector<vector<string>> board;
    vector<string> hand;
    int hand_tiles_played = 0;
    int score_played = 0;
};

int tile_points(const string& tile) {
    if (tile == "JOKER") {
        return 30;
    }
    return stoi(tile); 
}

int tile_id(const string& tile) {
    if (tile == "JOKER") return 52;
    int c = 0;
    switch (tile.back()) {
        case 'R': c = 0; break;
        case 'B': c = 1; break;
        case 'Y': c = 2; break;
        case 'K': c = 3; break;
        default:  return -1;
    }
    int num = stoi(tile);
    return c * 13 + (num - 1);
}

string id_to_tile(int id) {
    if (id == 52) return "JOKER";
    const char COLORS[4] = {'R', 'B', 'Y', 'K'};
    int c = id / 13;
    int num = (id % 13) + 1;
    return to_string(num) + COLORS[c];
}

//finds all valid sets from a given vector of tiles
vector<TileSet> valid_sets(vector<string> pool) {
    vector<TileSet> results; //form {tiles, point value, size}
    int jokers = 0;
    const char COLORS[4] = {'R', 'B', 'Y', 'K'};
    bool has_tile[4][14] = {false};
    auto color_index = [](char c) -> int {
        switch (c) {
            case 'R': return 0;
            case 'B': return 1;
            case 'Y': return 2;
            case 'K': return 3;
            default:  return -1;
        }
    };
    //populates 4*13 vector and counts jokers
    for (const auto& tile: pool){ //currently ignores duplicate tiles
        if (tile == "JOKER"){
            jokers++;
        } else {
            int c = color_index(tile.back());
            int num = stoi(tile);
            has_tile[c][num] = true;
            }
        }
    // check for groups
    for (int num = 1; num <= 13; num++){
        vector<string> options;
        for(int c = 0; c < 4; c++){
            if (has_tile[c][num]){  
                options.push_back(to_string(num) + COLORS[c]);
            }
        }
        int n = static_cast<int>(options.size());
        // add 3 tile groups
        if(n >= 3) { // 3 numbers
            for(int i = 0; i < n; i++){
                for (int j = i + 1; j < n; j++) {
                        for (int k = j + 1; k < n; k++) {
                            int score = tile_points(options[i]) + tile_points(options[j]) + tile_points(options[k]);
                            results.push_back({{options[i], options[j], options[k]}, score, 3});
                        }
                    }
            }   
        }
        if (n >= 2 && jokers >= 1){ // 2 numbers + 1 joker
            for(int i = 0; i < n; i++){
                for (int j = i + 1; j < n; j++) {
                    int score = tile_points(options[i]) + tile_points(options[j]) + tile_points("JOKER");
                    results.push_back({{options[i], options[j], "JOKER"}, score, 3});
                }
            }   
        }
        if (n >= 1 && jokers >= 2){ // 1 number + 2 jokers
           for(int i = 0; i < n; i++){
                int score = tile_points(options[i]) + 2*tile_points("JOKER");
                results.push_back({{options[i], "JOKER", "JOKER"}, score, 3});
           } 
        }
        // add 4 tile groups
        if(n == 4) { // 4 numbers
            int score = 0;
            for(int i = 0; i < 4; i++){
                score += tile_points(options[i]);
            }
            results.push_back({options, score, 4}); 
        }
        if (n >= 3 && jokers >= 1) { // 3 tiles + 1 joker
            for (int i = 0; i < n; i++) {
                for (int j = i + 1; j < n; j++) {
                    for (int k = j + 1; k < n; k++) {
                        int score = tile_points(options[i]) + tile_points(options[j]) + tile_points(options[k]) + tile_points("JOKER");
                        results.push_back({{options[i], options[j], options[k], "JOKER"}, score, 4});
                    }
                }
            }
        } 
        if (n >= 2 && jokers >= 2) { // 2 tiles + 2 jokers
            for (int i = 0; i < n; i++) {
                for (int j = i + 1; j < n; j++) {
                    int score = tile_points(options[i]) + tile_points(options[j]) + 2*tile_points("JOKER");
                    results.push_back({{options[i], options[j], "JOKER", "JOKER"}, score, 4});
                }
            }
        }
    }
    //checks for runs of length 3-5
    for (int i = 0; i <= 3; i++){
        for(int start = 1; start <= 11; start++){
            vector<string> current_run;
            int jokers_used = 0;
            int score = 0;
            for(int end = start; end <= 13 && current_run.size() < 5; end++){     
                if(has_tile[i][end]){
                    string tile = to_string(end) + COLORS[i];
                    current_run.push_back(tile);
                    score += tile_points(tile);
                } else if (jokers_used < jokers){
                    current_run.push_back("JOKER");
                    jokers_used++;
                    score += tile_points("JOKER");
                } else {
                    break;
                }
                if (current_run.size() >= 3 && jokers_used <static_cast<int>(current_run.size())) {
                    results.push_back({current_run, score, static_cast<int>(current_run.size())});
                }  
            }
        }
    }
    return results;
}

void find_plays(
    int index, //index in candidatesc(once we haev done dfs on a set we don't have to return)
    int board_left, //how many tiles from the original board do we still need to play>
    int total_used, //total tiles picked so far
    int current_score, //total score so far
    const vector<TileSet>& candidates, //valid sets from pool
    const vector<array<int, 53>>& usage, //for each candidate, which tiles are used
    const vector<vector<string>>& original_board, //board state before turn
    bool melded,
    int min_meld,
    int board_tiles_count, //num of board tiles (num of original board tiles or 0 if not melded)
    int pool_count[53], //how many copies of each pool tile remain unplayed
    int board_count[53], //how many copies of each board tile remain unused
    vector<int>& chosen, //indices of current chosen candidates in set
    vector<Play>& results //list of legal plays
) {
    //check if current current chosen sets make a legal play
    if(board_left == 0) { //current play uses all the mandatory board tiles
        int hand_played = total_used - board_tiles_count; //how many extra tiles have been added to the board
        if (hand_played >= 1 && (melded || current_score >= min_meld)){ 
        //we are playing a tile from hand and we are following meld rules
            Play new_play;
            new_play.hand_tiles_played = hand_played;
            new_play.score_played = current_score;
        //build new board
            if(!melded){
                new_play.board = original_board;
            } for (int c : chosen){
                new_play.board.push_back(candidates[c].tiles);
            }
            //build new hand from all unplayed tiles
            for(int id = 0; id < 53; id++) {
                for (int k = 0; k < pool_count[id]; k++){
                    new_play.hand.push_back(id_to_tile(id));
                }
            }
            //add new play
            results.push_back(new_play);
        }
    }
    //try adding new sets
    int m = static_cast<int>(candidates.size());
    //go through each index, try to add every set after it to the play recursively
    for (int i = index; i < m; i++) {
        bool ok_to_add = true;
        //check if we have enough tiles
        for(int id = 0; id < 53; id++){
            if(usage[i][id] > pool_count[id]){
                ok_to_add = false;
                break;
            }
        }
        if(!ok_to_add) continue;

        int covered_board = 0;
        int prev_board[53];
        for(int id = 0; id < 53; id++){
            prev_board[id] = board_count[id]; //make copy of which board tiles are covered by play
            if(usage[i][id] > 0){ //go through each tile in set to add
                pool_count[id] -= usage[i][id]; //remove from pool
                int used_from_board = min(board_count[id], usage[i][id]);//how many copies of given tile will be used from the board
                board_count[id] -= used_from_board; //reduce number of board tiles we need to use
                covered_board += used_from_board; // increase number of board tiles we have used
            }
        }
        chosen.push_back(i);
        //recurse
        find_plays(
            i, //ok if there are duplicate sets
            board_left - covered_board,
            total_used + candidates[i].size,
            current_score + candidates[i].score,
            candidates,
            usage,
            original_board,
            melded,
            min_meld,
            board_tiles_count,
            pool_count,
            board_count,
            chosen,
            results
        );
        //start all over
        chosen.pop_back();
        for (int id = 0; id < 53; id++) {
            pool_count[id] += usage[i][id];
            board_count[id] = prev_board[id];
        }
    }
}

vector<Play> valid_plays(const vector<TileSet>& candidates,
    const vector<string>& hand,
    const vector<vector<string>>& board,
    bool melded, int min_meld){
        vector<Play> results;
        int pool_count[53] = {0};
        int board_count[53] = {0};
        int board_tiles_count = 0;

        for(const auto &t : hand){
            pool_count[tile_id(t)]++;
        } 
        if (melded) {
            for(const auto& set : board){
                for(const auto& t: set){
                    int id = tile_id(t);
                    pool_count[id]++;
                    board_count[id]++;
                    board_tiles_count++;
                }
            }
        }
        //for each candidate, usage tracks which tiles are used in it
        int m = static_cast<int>(candidates.size());
        vector<array<int, 53>> usage(m);
        for (int i = 0; i < m; i++) {
            usage[i].fill(0);
            for (const auto& t : candidates[i].tiles) {
                usage[i][tile_id(t)]++;
            }
        }

        vector<int> chosen;
        find_plays(
            0,
            board_tiles_count,
            0,
            0,
            candidates,
            usage,
            board,
            melded,
            min_meld,
            board_tiles_count,
            pool_count,
            board_count,
            chosen,
            results
        );
    return results;
    }

int main() {
    json turn;
    cin >> turn;  // the whole turn is one JSON document
    vector<string> hand = turn["hand"].get<vector<string>>();
    vector<vector<string>> board = turn["board"].get<vector<vector<string>>>();
    bool melded = turn.value("you_melded", false);
    int min_meld=turn["rules"]["initial_meld_minimum"];
    //algorithm 
    vector<string> pool = hand;
    if (melded){
        for(const auto& set : board) {
            for(const auto& tile : set) {
                pool.push_back(tile);
            }
        }
    }
    vector<TileSet> candidates = valid_sets(pool);
    vector<Play> plays = valid_plays(candidates, hand, board, melded, min_meld);
    if (!plays.empty()) {
        Play best_play = plays[0];
        for(Play play : plays){
            if (play.score_played > best_play.score_played) best_play = play;
        }
        json reply = {
            {"board", best_play.board},
            {"hand", best_play.hand}
        };
        cout << reply.dump() << endl;
    } else {
        cout << json({{"draw", true}}).dump() << endl;
    }
    return 0;
}

    // //Reponse
    // if (found_move) {
    //     json reply = {
    //         {"board", new_board},
    //         {"hand", new_hand}
    //     };
    //     cout << reply.dump() << endl;
    // } else {
    //     cout << json({{"draw", true}}).dump() << endl;
    // }
    //return 0;
