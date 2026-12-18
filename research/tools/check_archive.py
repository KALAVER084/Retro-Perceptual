#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 KALAVER084. MIT licence: free to use, copy, modify and
# redistribute, with this notice; provided "as is", without warranty of any kind.
"""Check (and optionally request) Internet Archive copies of every source URL,
and fingerprint saved PDFs. Standard library only.

    python3 check_archive.py DOCUMENT.md            report which sources have a snapshot
    python3 check_archive.py DOCUMENT.md --save     also request captures of missing ones
    python3 check_archive.py --hash FOLDER          SHA-256 of every PDF in FOLDER

DOCUMENT.md is the record itself: the script reads the source catalogue lines
that start with "- **[KEY]**" and every <https://...> address on them, skipping
addresses that are already archive copies. The archive limits request rates,
so the script waits between calls; a requested capture can take minutes to appear.
"""

import hashlib, json, os, re, sys, time, urllib.parse, urllib.request

UA = {"User-Agent": "crt-record-archive-check/1.0"}


def sources(path):
    out, seen = [], set()
    for line in open(path, encoding="utf-8"):
        m = re.match(r"- \*\*\[([^\]]+)\]\*\*", line)
        if not m:
            continue
        for u in re.findall(r"<(https?://[^>]+)>", line):
            if "web.archive.org" in u or u in seen:
                continue
            seen.add(u)
            out.append((m.group(1), u))
    return out


def get(url, timeout=60):
    with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=timeout) as r:
        return r.read()


def snapshot(u):
    d = json.loads(
        get("https://archive.org/wayback/available?url=" + urllib.parse.quote(u, safe=""))
    )
    c = d.get("archived_snapshots", {}).get("closest")
    return c["url"] if c and c.get("available") else None


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == "--hash":
        folder = sys.argv[2]
        for name in sorted(os.listdir(folder)):
            if name.lower().endswith(".pdf"):
                print(
                    hashlib.sha256(open(os.path.join(folder, name), "rb").read()).hexdigest(),
                    name,
                )
        return
    if len(sys.argv) < 2:
        print(__doc__)
        return
    save = "--save" in sys.argv
    for key, u in sources(sys.argv[1]):
        try:
            snap = snapshot(u)
        except Exception as e:
            print(f"{key}\t{u}\terror: {e}")
            time.sleep(5)
            continue
        if snap:
            print(f"{key}\t{u}\t{snap}")
        elif save:
            try:
                get("https://web.archive.org/save/" + u, timeout=180)
                print(f"{key}\t{u}\tcapture requested")
            except Exception as e:
                print(f"{key}\t{u}\tcapture failed: {e}")
        else:
            print(f"{key}\t{u}\tNO SNAPSHOT")
        time.sleep(2)


if __name__ == "__main__":
    main()
