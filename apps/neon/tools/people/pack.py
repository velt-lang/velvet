"""saltlight (tool): packs the people that convert.py made into the archive tools/fetch-people.sh fetches, and says its SHA-256.

    python3 apps/neon/tools/people/pack.py <folder of the people> <archive.tar.gz>

The same files give the same bytes: no times and no names of whoever packs them are in it.
"""

import gzip
import hashlib
import os
import sys
import tarfile


def plain(entry):
    entry.uid = entry.gid = entry.mtime = 0
    entry.uname = entry.gname = ""
    entry.mode = 0o644
    return entry


def main():
    folder, archive = sys.argv[1:3]
    names = ["LICENSE.md", "NOTICE.txt"] + sorted(n for n in os.listdir(folder) if n.endswith(".glb"))
    with open(archive, "wb") as f, gzip.GzipFile("", "wb", fileobj=f, mtime=0) as packed:
        with tarfile.open(fileobj=packed, mode="w", format=tarfile.USTAR_FORMAT) as out:
            for name in names:
                out.add(os.path.join(folder, name), name, filter=plain)
    with open(archive, "rb") as f:
        print(hashlib.sha256(f.read()).hexdigest(), os.path.getsize(archive), "bytes,", len(names) - 2, "people")


if __name__ == "__main__":
    main()
