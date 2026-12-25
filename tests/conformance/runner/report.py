#!/usr/bin/env python3
"""ReUnix conformance report generator.

Reads results.tsv (id<TAB>category<TAB>status<TAB>detail) and metadata.json
written by run-conformance.sh, emits results.json, results.md and results.html,
and compares against an optional baseline results.json for regressions.
"""
import argparse
import html
import json
import os
import sys
from datetime import datetime, timezone


def load_baseline(path):
    if not path or not os.path.exists(path):
        return {}
    with open(path, encoding="utf-8") as fh:
        data = json.load(fh)
    return {t["id"]: t["status"] for t in data.get("tests", [])}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tsv", required=True)
    ap.add_argument("--meta", required=True)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--baseline", default=None)
    args = ap.parse_args()

    with open(args.meta, encoding="utf-8") as fh:
        meta = json.load(fh)
    baseline = load_baseline(args.baseline)

    tests = []
    with open(args.tsv, encoding="utf-8") as fh:
        for line in fh:
            line = line.rstrip("\n")
            if not line:
                continue
            parts = line.split("\t")
            while len(parts) < 4:
                parts.append("")
            tid, category, status, detail = parts[:4]
            tests.append({
                "id": tid,
                "category": category,
                "status": status,
                "detail": detail[:400],
            })

    order = ["PASS", "FAIL", "UNSUPPORTED", "NOT_RUN"]
    counts = {k: 0 for k in order}
    for t in tests:
        counts[t["status"]] = counts.get(t["status"], 0) + 1
    total = len(tests)
    pass_rate = (100.0 * counts["PASS"] / total) if total else 0.0

    categories = {}
    for t in tests:
        c = categories.setdefault(t["category"], {k: 0 for k in order})
        c[t["status"]] = c.get(t["status"], 0) + 1

    regressions = []
    for t in tests:
        prev = baseline.get(t["id"])
        if prev == "PASS" and t["status"] != "PASS":
            regressions.append({"id": t["id"], "previous": prev, "current": t["status"]})

    result = {
        "generated_at": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "meta": meta,
        "summary": {
            "total": total,
            "pass": counts["PASS"],
            "fail": counts["FAIL"],
            "unsupported": counts["UNSUPPORTED"],
            "not_run": counts["NOT_RUN"],
            "pass_rate_percent": round(pass_rate, 2),
        },
        "categories": categories,
        "regressions": regressions,
        "tests": tests,
    }

    os.makedirs(args.out_dir, exist_ok=True)
    with open(os.path.join(args.out_dir, "results.json"), "w", encoding="utf-8") as fh:
        json.dump(result, fh, indent=2)
        fh.write("\n")

    md = []
    md.append("# ReUnix Conformance Test Results")
    md.append("")
    md.append("Engineering test-suite measurement only; not an official Open Group certification result.")
    md.append("")
    md.append("| Field | Value |")
    md.append("| --- | --- |")
    for key in ["commit", "image", "image_sha256", "qemu", "target", "suite"]:
        if key in meta:
            md.append(f"| {key} | {meta[key]} |")
    md.append("")
    md.append("## Summary")
    md.append("")
    md.append("| Status | Count |")
    md.append("| --- | --- |")
    for k in order:
        md.append(f"| {k} | {counts[k]} |")
    md.append(f"| Total | {total} |")
    md.append("")
    md.append(f"Pass rate: {counts['PASS']}/{total} ({pass_rate:.2f}%) of executed and build-classified checks.")
    md.append("")
    md.append("## By category")
    md.append("")
    md.append("| Category | PASS | FAIL | UNSUPPORTED | NOT_RUN |")
    md.append("| --- | --- | --- | --- | --- |")
    for cat in sorted(categories):
        c = categories[cat]
        md.append(f"| {cat} | {c['PASS']} | {c['FAIL']} | {c['UNSUPPORTED']} | {c['NOT_RUN']} |")
    md.append("")
    if regressions:
        md.append("## Regressions vs baseline")
        md.append("")
        for r in regressions:
            md.append(f"- `{r['id']}`: {r['previous']} -> {r['current']}")
        md.append("")
    md.append("## Results")
    md.append("")
    md.append("| Test | Category | Status | Detail |")
    md.append("| --- | --- | --- | --- |")
    for t in tests:
        detail = t["detail"].replace("|", "/").replace("\n", " ")[:180]
        md.append(f"| {t['id']} | {t['category']} | {t['status']} | {detail} |")
    md.append("")
    with open(os.path.join(args.out_dir, "results.md"), "w", encoding="utf-8") as fh:
        fh.write("\n".join(md))

    rows = []
    for t in tests:
        rows.append(
            "<tr class='%s'><td>%s</td><td>%s</td><td>%s</td><td>%s</td></tr>"
            % (
                t["status"].lower(),
                html.escape(t["id"]),
                html.escape(t["category"]),
                html.escape(t["status"]),
                html.escape(t["detail"]),
            )
        )
    cat_rows = []
    for cat in sorted(categories):
        c = categories[cat]
        cat_rows.append(
            "<tr><td>%s</td><td>%d</td><td>%d</td><td>%d</td><td>%d</td></tr>"
            % (html.escape(cat), c["PASS"], c["FAIL"], c["UNSUPPORTED"], c["NOT_RUN"])
        )
    page = """<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<title>ReUnix Conformance Results</title>
<style>
body{font-family:system-ui,sans-serif;margin:2rem;color:#1a1a1a}
table{border-collapse:collapse;margin:1rem 0}
td,th{border:1px solid #bbb;padding:.35rem .6rem;text-align:left}
.pass{background:#e7f6e7}.fail{background:#fbe7e7}.unsupported{background:#f4f1de}.not_run{background:#ececec}
</style></head><body>
<h1>ReUnix Conformance Test Results</h1>
<p>Engineering test-suite measurement only; not an official Open Group certification result.</p>
<p>Generated: %s</p>
<h2>Summary</h2>
<p>PASS: %d &middot; FAIL: %d &middot; UNSUPPORTED: %d &middot; NOT_RUN: %d &middot; Total: %d &middot; Pass rate: %.2f%%</p>
<h2>By category</h2>
<table><tr><th>Category</th><th>PASS</th><th>FAIL</th><th>UNSUPPORTED</th><th>NOT_RUN</th></tr>%s</table>
<h2>Results</h2>
<table><tr><th>Test</th><th>Category</th><th>Status</th><th>Detail</th></tr>%s</table>
</body></html>
""" % (
        result["generated_at"], counts["PASS"], counts["FAIL"], counts["UNSUPPORTED"],
        counts["NOT_RUN"], total, pass_rate, "".join(cat_rows), "".join(rows),
    )
    with open(os.path.join(args.out_dir, "results.html"), "w", encoding="utf-8") as fh:
        fh.write(page)

    print(
        "CONFORMANCE: total=%d pass=%d fail=%d unsupported=%d not_run=%d pass_rate=%.2f%%"
        % (total, counts["PASS"], counts["FAIL"], counts["UNSUPPORTED"], counts["NOT_RUN"], pass_rate)
    )
    if regressions:
        print("REGRESSIONS: " + ", ".join(r["id"] for r in regressions))


if __name__ == "__main__":
    sys.exit(main())
