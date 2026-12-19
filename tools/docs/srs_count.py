#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – counts docs/SRS.md by its own tables (the "recounted by script" numbers in its summary and in 7.2).
#   python3 tools/docs/srs_count.py [docs/SRS.md]
# Reads: milestone (### M), epic (#### E), feature (##### F) and story (###### S) headings; each story's facet row (its
# last cell is the status); each task row (| T... | ... | status |); requirement bullets (- **REQ-...**) in section 7;
# the NFR (| **NFR-...** |) and constraint (| **CON-...** |) rows. Features, epics and milestones get the status
# derived by the SRS's own rule (7.2): done when all stories are done or deferred; in progress when some are done or in
# progress; else ready (or deferred when all are deferred).
import re, sys
from collections import Counter, defaultdict

S = ["proposed", "ready", "in progress", "done", "deferred"]
text = open(sys.argv[1] if len(sys.argv) > 1 else "docs/SRS.md", encoding="utf-8").read().split("\n")
sec7 = False
ms = ep = ft = None
stories, tasks = {}, []           # story id -> (milestone, epic, feature, status); tasks: (milestone, status)
story = None; want_facet = False
reqs = set()
for line in text:
    if line.startswith("## 7."): sec7 = True
    elif line.startswith("## 8."): sec7 = False
    m = re.match(r"^### (M\d) ", line)
    if m and sec7: ms = m.group(1); continue
    m = re.match(r"^#### (E\d+\.\d+) ", line)
    if m and sec7: ep = m.group(1); continue
    m = re.match(r"^##### (F[\d.]+) ", line)
    if m and sec7: ft = m.group(1); continue
    m = re.match(r"^###### (S[\d.]+) ", line)
    if m and sec7: story = m.group(1); want_facet = True; continue
    if sec7 and want_facet and line.startswith("|") and not line.startswith("|---") and "Domain" not in line:
        st = line.strip().strip("|").split("|")[-1].strip()
        stories[story] = (ms, ep, ft, st); want_facet = False; continue
    m = re.match(r"^\| (T[\d.]+[a-z]) \|", line)
    if m and sec7: tasks.append((ms, line.strip().strip("|").split("|")[-1].strip())); continue
    if sec7:
        for r in re.findall(r"^- \*\*(REQ-[A-Z]+-\d+)\*\*", line): reqs.add(r)
nfr = {r for l in text for r in re.findall(r"^\| \*\*(NFR-[A-Z0-9]+-\d+)\*\*", l)}
con = {r for l in text for r in re.findall(r"^\| \*\*(CON-\d+)\*\*", l)}

def derive(sts):
    if all(s == "deferred" for s in sts): return "deferred"
    if all(s in ("done", "deferred") for s in sts): return "done"
    if any(s in ("done", "in progress") for s in sts): return "in progress"
    return "ready"
def roll(key):
    g = defaultdict(list)
    for sid, v in stories.items(): g[v[key]].append(v[3])
    return Counter(derive(v) for v in g.values()), len(g)

bad = [s for s in list(c for _, c in tasks) + [v[3] for v in stories.values()] if s not in S]
print("unknown status cells:", sorted(set(bad)) or "none")
print("| Level | " + " | ".join(S) + " | Total |")
for name, key in (("Milestones", 0), ("Epics", 1), ("Features", 2)):
    c, n = roll(key); print(f"| {name} | " + " | ".join(str(c[s]) for s in S) + f" | {n} |")
c = Counter(v[3] for v in stories.values()); print("| Stories | " + " | ".join(str(c[s]) for s in S) + f" | {len(stories)} |")
c = Counter(s for _, s in tasks); print("| Tasks | " + " | ".join(str(c[s]) for s in S) + f" | {len(tasks)} |")
print("\nTasks by milestone:")
for m in sorted({m for m, _ in tasks}):
    c = Counter(s for mm, s in tasks if mm == m); print(f"| {m} | " + " | ".join(str(c[s]) for s in S) + f" | {sum(c.values())} |")
print(f"\nrequirements in section 7: {len(reqs)}; non-functional: {len(nfr)}; constraints: {len(con)}")
