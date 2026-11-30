#!/usr/bin/env python3
"""Read the Meson test log and fail for each test that failed and is not known.

Usage: check-tests.py TESTLOG.json KNOWN-FAILURES TARGET

Each line of the known-failures file has a target (a shell pattern), a test name,
and a reason after "#". These tests fail in the same way in the original code
(Pango 1.59.0 with GLib). A known test that passes is reported, and it is not an error.
"""
import fnmatch
import json
import os
import sys


def known_failures(path, target):
    names = set()
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            pattern, name = line.split()[:2]
            if fnmatch.fnmatch(target, pattern):
                names.add(name)
    return names


def main():
    log, known_file, target = sys.argv[1:4]
    known = known_failures(known_file, target)
    results = []
    with open(log, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if line:
                results.append(json.loads(line))

    bad = []
    expected = []
    counts = {}
    for r in results:
        name = r["name"].split(":")[-1]
        status = r["result"]
        counts[status] = counts.get(status, 0) + 1
        if status in ("OK", "SKIP", "EXPECTEDFAIL"):
            continue
        (expected if name in known else bad).append((name, status))

    lines = [f"### Tests ({target})", ""]
    lines.append(", ".join(f"{k}: {v}" for k, v in sorted(counts.items())))
    for name, status in expected:
        lines.append(f"- known failure: `{name}` ({status})")
    for name, status in bad:
        lines.append(f"- **FAILED: `{name}` ({status})**")
    # Show what the failed tests printed. The Meson summary has only the name.
    for r in results:
        name = r["name"].split(":")[-1]
        if r["result"] in ("OK", "SKIP", "EXPECTEDFAIL") or name in known:
            continue
        out = (r.get("stdout") or "") + (r.get("stderr") or "")
        tail = "\n".join(out.splitlines()[-40:])
        print(f"::group::output of {name} ({r['result']})")
        print(tail)
        print("::endgroup::")

    text = "\n".join(lines) + "\n"
    print(text)
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as f:
            f.write(text)

    sys.exit(1 if bad else 0)


main()
