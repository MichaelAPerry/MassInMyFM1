#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Regenerate everything under data/lectionary from the cached sources.

  python3 tools/lectionary/build_lectionary.py --cache DIR [--fetch] [--external DIR]

DIR holds the lectionary HTML pages (see firmware_names.PAGES) and pg1581.txt saved as dr.txt.
--fetch downloads whatever is missing (catholic-resources.org pages and the Gutenberg text).
--external DIR also re-runs the spot-check against saved catholicgallery.org daily pages.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def run(*args):
    subprocess.run([sys.executable] + list(args), check=True, cwd=ROOT)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cache", required=True)
    ap.add_argument("--fetch", action="store_true")
    ap.add_argument("--external")
    a = ap.parse_args()
    dr = os.path.join(a.cache, "dr.txt")
    if a.fetch and not os.path.exists(dr):
        os.makedirs(a.cache, exist_ok=True)
        subprocess.run(["curl", "-sL", "-o", dr, "https://www.gutenberg.org/cache/epub/1581/pg1581.txt"], check=True)
    refs = [os.path.join(HERE, "build_references.py"), "--cache", a.cache, "--out", "data/lectionary"]
    run(*(refs + (["--fetch"] if a.fetch else [])))
    run(os.path.join(HERE, "build_gospels.py"), "--dr", dr, "--data", "data/lectionary")
    cc = [os.path.join(HERE, "crosscheck.py")] + (["--external", a.external] if a.external else [])
    run(*cc)
    run(os.path.join(HERE, "size_report.py"))


if __name__ == "__main__":
    main()
