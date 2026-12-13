# Executable specification for the caret/selection relocation used by
# formatCode() in NppAStyle/PluginDefinition.cpp (mapFullFormatPos and
# its helpers). This is a MODEL test: it re-implements the algorithm in
# Python and verifies the CONTRACT (non-whitespace rank is preserved,
# positions stay within document bounds) plus hand-computed cases for
# line shifts, re-indentation and brace-style line splitting.
# If mapFullFormatPos() changes, update this model and run:
#     py -3 test_format_position_map.py
# Exit code 0 = all cases pass (fuzz failures are printed, check output).

def rank_of_ws(t):  # returns (ws_count, ) prefix arrays
    n = len(t)
    ws = [0]*(n+1)
    for i, ch in enumerate(t):
        ws[i+1] = ws[i] + (1 if ch in " \t\r\n" else 0)
    return ws

def pos_of_rank(t, wsn, r):  # first pos p with (non-ws count before p) == r
    lo, hi = 0, len(t)
    while lo < hi:
        mid = (lo + hi) // 2
        if mid - wsn[mid] < r: lo = mid + 1
        else: hi = mid
    while lo < len(t) and t[lo] in " \t\r\n": lo += 1   # land on the char itself
    return lo

def map_pos(old, new, pos):
    wso, wsn = rank_of_ws(old), rank_of_ws(new)
    r = pos - wso[pos]                 # non-ws chars strictly before pos
    ws_at = wso[pos]
    p = pos
    while p < len(old) and old[p] in " \t\r\n": p += 1
    k = wso[p] - ws_at
    q = pos
    while q > 0 and old[q-1] in " \t\r\n": q -= 1
    m = ws_at - wso[q]
    if p >= len(old):                  # only trailing ws/EOF after pos
        total = len(new) - wsn[len(new)]
        np_ = pos_of_rank(new, wsn, r) if r <= total else len(new)
        return min(np_, len(new))
    if m == 0:                         # caret directly after a code char
        return pos_of_rank(new, wsn, r - 1) + 1 if r > 0 else pos_of_rank(new, wsn, 0)
    P = pos_of_rank(new, wsn, r)       # old t[p] == new non-ws char #r at P
    Q = P
    while Q > 0 and new[Q-1] in " \t\r\n": Q -= 1
    K = wsn[P] - wsn[Q]
    return P - (K * m) // (m + k)

old = (
    "int main() {\n"
    "  int a = 1;\n"
    "  if (a) {\n"
    "    foo(a, \"some longer argument here\");\n"
    "  }\n"
    "}\n"
)
new = (
    "// banner comment inserted by formatting\n"     # NOT from AStyle, sim
    "int main()\n"
    "{\n"
    "    int a = 1;\n"
    "    if (a)\n"
    "    {\n"
    "        foo(a, \"some longer argument here\");\n"
    "    }\n"
    "}\n"
)
# NOTE: banner comment violates the checksum invariant - drop it for the
# honest AStyle-sim; test it separately as the "foreign change" fallback.
new_astyle = new.replace("// banner comment inserted by formatting\n", "")

def lcol(t, p):
    return t.count("\n",0,p), p-(t.rfind("\n",0,p)+1)

def rel(o, n, p, exp):
    np_ = map_pos(o, n, p)
    got = lcol(n, np_)
    ok = got == exp
    print(("PASS" if ok else "FAIL"), f"{got} expected {exp}")
    return ok

r = []
# 1) caret mid-code on foo line, +3 line shift, re-indented line
r.append(rel(old, new_astyle, old.index("foo(a") + 4, (5, 12)))
# 2) caret at EOL of "int a = 1;" line -> EOL of the same line in new
p = old.index("  int a = 1;") + len("  int a = 1;")
r.append(rel(old, new_astyle, p, (2, 14)))
# 3) caret inside indentation of "  if (a) {" (old col 1, left of code)
p = old.index("  if (a) {") + 1
r.append(rel(old, new_astyle, p, (3, 1)))  # gap-relative: caret at 2/3 of the
# gap ;..i (old "\n  ") -> 2/3 of new gap ("\n    ") = col 1
# 4) caret right after the '{' of "int main() {" (brace splits to its own line)
p = old.index("int main() {") + len("int main() {")
r.append(rel(old, new_astyle, p, (1, 1)))
# 5) duplicate lines, caret on 2nd x();
o2 = "int f() {\n  x();\n  x();\n}\n"
n2 = "int f()\n{\n    x();\n    x();\n}\n"
r.append(rel(o2, n2, o2.rindex("x();") + 2, (3, 6)))
# 6) caret at doc end: maps to the last code char's line end - the exact
# EOF offset moves when trailing newline/ws changes; harmless for carets
r.append(rel(old, new_astyle, len(old), (8, 0)))
# 7) foreign-change fallback (checksum invariant violated - must not crash)
map_pos(old, "totally different\n", 10)
print("end pos clamp:", map_pos(old, "totally different\n", len(old)))
print("core:", "OK" if all(r) else r)

# --- fuzz: random safe documents, all positions, AStyle-safe edits only ---
# (AStyle-safe = whitespace-only changes: indent changes, adding/removing
# spaces, splitting/joining at brace-ish spots stays non-ws-safe)
import random
random.seed(4)
alphabet = "abc(){}=;, \t\n\"xy12.+"
bad = 0
for trial in range(300):
    o = "".join(random.choice(alphabet) for _ in range(random.randint(0, 120)))
    if "\r" in o: continue
    # new: whitespace-only transformation - insert/delete ws at random spots
    n = list(o)
    for _ in range(random.randint(0, 15)):
        i = random.randrange(len(n) + 1)
        op = random.choice("idr")
        if op == "i": n.insert(i, random.choice(" \t"))
        elif op == "d":
            ws = [j for j, c in enumerate(n) if c in " \t"]
            if ws: n.pop(random.choice(ws))
        else:
            ws = [j for j, c in enumerate(n) if c == "\n"]
            if ws: n[ws.index(random.choice(ws))] = random.choice("\n\n\r\n")
    n = "".join(n)
    # invariant: non-ws streams equal
    if "".join(c for c in o if not c.isspace()) != "".join(c for c in n if not c.isspace()):
        continue
    for pos in range(len(o) + 1):
        np_ = map_pos(o, n, pos)
        if np_ > len(n):
            bad += 1
        # invariant: non-ws rank preserved (except trailing-ws clamp cases)
        wo, wn = rank_of_ws(o), rank_of_ws(n)
        if np_ < len(n) and (pos - wo[pos]) != (np_ - wn[np_]) and not (pos - wo[pos]) > (len(n) - wn[len(n)]):
            bad += 1
print("fuzz rank/bounds violations:", bad)
import sys
sys.exit(0 if all(r) and bad == 0 else 1)
