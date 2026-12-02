#!/usr/bin/env python3
"""Night of War — Python reference of the differential fuzz, v1 safe captures.

One action per turn for the whole army. Directions 0 UP (y-1), 1 LEFT (x-1),
2 DOWN (y+1), 3 RIGHT (x+1); a soldier cannot move backwards. An attack
(ATTACK_COST bucks) kills an enemy of level <= ours in range 2, not behind.
The exact range is not published: we only attack inside the safe subset
(Manhattan <= 2 and strictly ahead) and fear the wide one (Chebyshev <= 2,
not strictly behind).
Turn: attack when possible; else the move with the best score: capture a
block (CAPTURE / STEAL), DANGER when an enemy able to pay could hit us there,
THREAT when we could hit an enemy from there; WAIT when no move beats
staying put.
"""
import sys

DIRECTIONS = ("UP", "LEFT", "DOWN", "RIGHT")
STEP = ((0, -1), (-1, 0), (0, 1), (1, 0))
ATTACK_COST = 35
ATTACK_RANGE = 2
CAPTURE = 10
STEAL = 15
DANGER = 100
THREAT = 50


def ahead(dx, dy, facing):
    """Component of (dx, dy) along the facing direction."""
    fx, fy = STEP[facing]
    return dx * fx + dy * fy


def can_hit_safe(src, facing, dst):
    dx, dy = dst[0] - src[0], dst[1] - src[1]
    return abs(dx) + abs(dy) <= ATTACK_RANGE and ahead(dx, dy, facing) >= 1


def can_hit_wide(src, facing, dst):
    dx, dy = dst[0] - src[0], dst[1] - src[1]
    return max(abs(dx), abs(dy)) <= ATTACK_RANGE and ahead(dx, dy, facing) >= 0


def decide(me, size, bucks, opp_bucks, owners, soldiers):
    mine = sorted((s for s in soldiers if s["owner"] == me), key=lambda s: s["id"])
    enemies = sorted((s for s in soldiers if s["owner"] != me), key=lambda s: s["id"])
    if bucks >= ATTACK_COST:
        for s in mine:
            for e in enemies:
                if e["level"] <= s["level"] and can_hit_safe((s["x"], s["y"]), s["dir"], (e["x"], e["y"])):
                    return "ATTACK %d %d" % (s["id"], e["id"])
    occupied = {(s["x"], s["y"]) for s in soldiers}

    def danger(pos, level):
        return opp_bucks >= ATTACK_COST and any(
            e["level"] >= level and can_hit_wide((e["x"], e["y"]), e["dir"], pos) for e in enemies)

    best, best_score = "WAIT", -DANGER if any(danger((s["x"], s["y"]), s["level"]) for s in mine) else 0
    for s in mine:
        for d, (dx, dy) in enumerate(STEP):
            if d == (s["dir"] + 2) % 4:
                continue
            pos = (s["x"] + dx, s["y"] + dy)
            if not (0 <= pos[0] < size and 0 <= pos[1] < size) or pos in occupied:
                continue
            owner = owners.get(pos, -1)
            score = 0 if owner == me else STEAL if owner >= 0 else CAPTURE
            if danger(pos, s["level"]):
                score -= DANGER
            if bucks >= ATTACK_COST and any(can_hit_safe(pos, d, (e["x"], e["y"])) and e["level"] <= s["level"] for e in enemies):
                score += THREAT
            if score > best_score:
                best, best_score = "MOVE %d %s" % (s["id"], DIRECTIONS[d]), score
    return best


def main():
    tokens = (int(t) for line in iter(sys.stdin.readline, "") for t in line.split())
    try:
        me, size = next(tokens), next(tokens)
        while True:
            bucks, opp_bucks = next(tokens), next(tokens)
            owners = {}
            for _ in range(size * size):
                owner, x, y = next(tokens), next(tokens), next(tokens)
                owners[(x, y)] = owner
            soldiers = []
            for _ in range(next(tokens)):
                owner, x, y, ident, level, facing = (next(tokens) for _ in range(6))
                soldiers.append({"owner": owner, "x": x, "y": y, "id": ident, "level": level, "dir": facing % 4})
            print(decide(me, size, bucks, opp_bucks, owners, soldiers), flush=True)
    except StopIteration:
        return


if __name__ == "__main__":
    main()
