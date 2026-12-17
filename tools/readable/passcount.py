#!/usr/bin/env python3
"""build.sh helper: the source-built function count must not drop.

    passcount.py matching   record the count of a passing full build
    passcount.py check      refuse a count below the last recorded one

A delinks.txt entry whose file is gone does not fail the build: dsd fills the range
with retail bytes and the ROM stays identical. The layout gate catches a missing path;
this catches the rest (a symbol a source no longer defines, an entry that silently
stopped compiling). Both numbers come from build/rombuild-report.json.
"""
import json
import pathlib
import sys

BUILD = pathlib.Path(__file__).resolve().parents[2] / "build"
STAMP = BUILD / "readable-pass.json"


def main():
    mode = sys.argv[1]
    report = json.loads((BUILD / "rombuild-report.json").read_text(encoding="utf-8"))
    sb = report["analysis"]["sourceBuild"]
    now = {"reproducingFunctions": sb["reproducingFunctions"],
           "mismatchingFunctions": sb["mismatchingFunctions"],
           "enrolledFiles": report["enrolledFiles"]}
    if report["status"] != "passed" or now["mismatchingFunctions"]:
        sys.exit(f"!! rombuild status {report['status']}, "
                 f"{now['mismatchingFunctions']} mismatching function(s)")
    print(f"source-built functions: {now['reproducingFunctions']:,} reproducing, "
          f"{now['enrolledFiles']:,} enrolled files")
    if mode == "matching":
        STAMP.write_text(json.dumps(now) + "\n", encoding="utf-8")
        return
    if not STAMP.is_file():
        print("(no matching PASS recorded yet: run ./build.sh matching once)")
        return
    last = json.loads(STAMP.read_text(encoding="utf-8"))
    for k in ("reproducingFunctions", "enrolledFiles"):
        if now[k] < last[k]:
            sys.exit(f"!! {k} dropped from {last[k]:,} to {now[k]:,} since the last "
                     f"matching PASS: a source stopped building (retail bytes filled in)")


if __name__ == "__main__":
    main()
