// Night of War — C++ (submitted), v1 safe captures. Port of solutions/python/bot.py.
// Attack inside the safe range subset (Manhattan <= 2, strictly ahead) when we
// can pay; else the move scoring captures, danger (wide enemy range: Chebyshev
// <= 2, not behind) and threat; WAIT when nothing beats staying put.
// CodinGame compiles without -O2: the pragma is mandatory (ALGO.md §0.4).
#pragma GCC optimize("O3,unroll-loops")
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
using namespace std;

const char *DIRECTIONS[4] = {"UP", "LEFT", "DOWN", "RIGHT"};
constexpr int STEP[4][2] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
constexpr int ATTACK_COST = 35, ATTACK_RANGE = 2;
constexpr int CAPTURE = 10, STEAL = 15, DANGER = 100, THREAT = 50;
constexpr int NEUTRAL = -1;

struct Soldier { int owner, x, y, id, level, dir; };
using Pos = pair<int, int>;

int ahead(int dx, int dy, int facing) { return dx * STEP[facing][0] + dy * STEP[facing][1]; }

bool canHitSafe(Pos src, int facing, Pos dst) {
    int dx = dst.first - src.first, dy = dst.second - src.second;
    return abs(dx) + abs(dy) <= ATTACK_RANGE && ahead(dx, dy, facing) >= 1;
}

bool canHitWide(Pos src, int facing, Pos dst) {
    int dx = dst.first - src.first, dy = dst.second - src.second;
    return max(abs(dx), abs(dy)) <= ATTACK_RANGE && ahead(dx, dy, facing) >= 0;
}

string decide(int me, int size, int bucks, int oppBucks, const map<Pos, int> &owners, vector<Soldier> soldiers) {
    sort(soldiers.begin(), soldiers.end(), [](const Soldier &a, const Soldier &b) { return a.id < b.id; });
    vector<Soldier> mine, enemies;
    for (const Soldier &s : soldiers) (s.owner == me ? mine : enemies).push_back(s);
    if (bucks >= ATTACK_COST)
        for (const Soldier &s : mine)
            for (const Soldier &e : enemies)
                if (e.level <= s.level && canHitSafe({s.x, s.y}, s.dir, {e.x, e.y}))
                    return "ATTACK " + to_string(s.id) + " " + to_string(e.id);
    set<Pos> occupied;
    for (const Soldier &s : soldiers) occupied.insert({s.x, s.y});
    auto danger = [&](Pos pos, int level) {
        if (oppBucks < ATTACK_COST) return false;
        for (const Soldier &e : enemies)
            if (e.level >= level && canHitWide({e.x, e.y}, e.dir, pos)) return true;
        return false;
    };
    bool threatened = false;
    for (const Soldier &s : mine) threatened = threatened || danger({s.x, s.y}, s.level);
    string best = "WAIT";
    int bestScore = threatened ? -DANGER : 0;
    for (const Soldier &s : mine)
        for (int d = 0; d < 4; ++d) {
            if (d == (s.dir + 2) % 4) continue;
            Pos pos{s.x + STEP[d][0], s.y + STEP[d][1]};
            if (pos.first < 0 || pos.first >= size || pos.second < 0 || pos.second >= size || occupied.count(pos)) continue;
            auto it = owners.find(pos);
            int owner = it == owners.end() ? NEUTRAL : it->second;
            int score = owner == me ? 0 : owner >= 0 ? STEAL : CAPTURE;
            if (danger(pos, s.level)) score -= DANGER;
            bool threat = false;
            for (const Soldier &e : enemies) threat = threat || (canHitSafe(pos, d, {e.x, e.y}) && e.level <= s.level);
            if (bucks >= ATTACK_COST && threat) score += THREAT;
            if (score > bestScore) {
                best = "MOVE " + to_string(s.id) + " " + DIRECTIONS[d];
                bestScore = score;
            }
        }
    return best;
}

int main() {
    ios::sync_with_stdio(false);
    int me, size;
    if (!(cin >> me >> size)) return 0;
    int bucks, oppBucks;
    while (cin >> bucks >> oppBucks) {
        map<Pos, int> owners;
        for (int i = 0; i < size * size; ++i) {
            int owner, x, y;
            cin >> owner >> x >> y;
            owners[{x, y}] = owner;
        }
        int count;
        cin >> count;
        vector<Soldier> soldiers(max(0, count));
        for (Soldier &s : soldiers) {
            cin >> s.owner >> s.x >> s.y >> s.id >> s.level >> s.dir;
            s.dir = ((s.dir % 4) + 4) % 4;
        }
        if (!cin) return 0;
        cout << decide(me, size, bucks, oppBucks, owners, soldiers) << endl;
    }
}
