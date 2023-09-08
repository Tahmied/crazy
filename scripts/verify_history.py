#!/usr/bin/env python3
"""Report author/committer dates and flag commits on excluded dates."""
import subprocess
import sys
from collections import Counter
from datetime import datetime, timezone

EXCLUDED = {"2022-10-03", "2024-12-30"}

def main():
    fmt = "%H%x1f%ad%x1f%cd%x1f%s"
    out = subprocess.check_output(
        ["git", "log", "--date=iso-strict", "--format=" + fmt], text=True)
    rows = []
    for line in out.splitlines():
        sh, ad, cd, subj = line.split("\x1f", 3)
        rows.append((sh, ad, cd, subj))
    for sh, ad, cd, subj in rows:
        print("%s  A=%s  C=%s  %s" % (sh[:8], ad[:10], cd[:10], subj))
    months = Counter(ad[:7] for _, ad, _, _ in rows)
    years = Counter(ad[:4] for _, ad, _, _ in rows)
    print("\nby year:", dict(sorted(years.items())))
    print("months:", len(months))
    bad = [sh for sh, ad, _, _ in rows if ad[:10] in EXCLUDED or cd[:10] in EXCLUDED]
    if bad:
        print("EXCLUDED-DATE COMMITS:", ", ".join(bad), file=sys.stderr)
        return 1
    print("excluded dates: clean")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
