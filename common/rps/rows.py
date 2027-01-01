#!/usr/bin/env python3
"""common/rps: requests a second and latency of one page behind HTTP; server and load generator on cores of their own. After poc/ssr-cores/http/rows.py of Velt.

rows.py <dir with the programs> <rounds> <ms> <connections> <server cores> <paths> <servers> <workers>, all lists with commas. The first <workers> of the server's cores are
the server's, the machine's other cores the generator's. Servers: shop, hand (programs in the dir), react (react.mjs there). Runs are interleaved: every round starts each
server once at each worker count, and keeps its busiest threads on a core each, as the system else puts two on one. Every page is compared with the first one that the
server gave; that the servers give the same page is checked before (run.sh). LOAD_RATE=<requests/s>: an open loop, whose latency counts from when a request was due.
Rows: requests/s best (median, lowest); p50, p99 and p99.9 in us, medians; the server's CPU time a request, user and system, us; the generator's share of its cores.
"""
import os
import signal
import socket
import statistics
import subprocess
import sys
import time

where, rounds, ms, conns = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
cores, paths, servers = sys.argv[5].split(","), sys.argv[6].split(","), sys.argv[7].split(",")
workers = [int(w) for w in sys.argv[8].split(",")]
others = [str(c) for c in range(os.cpu_count()) if str(c) not in cores]
TICK = os.sysconf("SC_CLK_TCK")


def command(server, port, w):
    return ["node", f"{where}/react.mjs", port, str(w)] if server == "react" else [f"{where}/{server}", port]


def cpu(pid):
    """User and system seconds of a process, its threads and its children."""
    todo, user, system = [pid], 0, 0
    while todo:
        p = todo.pop()
        f = open(f"/proc/{p}/stat").read().rsplit(")", 1)[1].split()
        user, system = user + int(f[11]), system + int(f[12])
        for t in os.listdir(f"/proc/{p}/task"):
            todo += [int(c) for c in open(f"/proc/{p}/task/{t}/children").read().split()]
    return user / TICK, system / TICK


def spread(pid, w):
    """Gives each of the w busiest threads (a Node process's, with a cluster) a core of its own."""
    todo, threads = [pid], []
    while todo:
        p = todo.pop()
        for t in os.listdir(f"/proc/{p}/task"):
            todo += [int(c) for c in open(f"/proc/{p}/task/{t}/children").read().split()]
            f = open(f"/proc/{p}/task/{t}/stat").read().rsplit(")", 1)[1].split()
            threads.append((int(f[11]) + int(f[12]), int(t)))
    for i, (_, t) in enumerate(sorted(threads, reverse=True)[:w]):
        os.sched_setaffinity(t, {int(cores[i])})


def wait(port, proc):
    for _ in range(200):
        try:
            socket.create_connection(("127.0.0.1", int(port)), 1).close()
            return
        except OSError:
            if proc.poll() is not None:
                sys.exit(f"{proc.args}: ended with {proc.returncode}")
            time.sleep(0.02)
    sys.exit(f"{proc.args}: not listening")


def body(port, path):
    return subprocess.run(["curl", "-sf", f"http://127.0.0.1:{port}{path}"], capture_output=True, check=True).stdout


got, size = {}, {}
for r in range(rounds):
    for w in workers if r % 2 == 0 else workers[::-1]:
        for s in servers if r % 2 == 0 else servers[::-1]:
            with socket.socket() as free:
                free.bind(("127.0.0.1", 0))
                port = str(free.getsockname()[1])
            proc = subprocess.Popen(
                ["taskset", "-c", ",".join(cores[:w]), *command(s, port, w)],
                env={**os.environ, "VELT_THREADS": str(w)}, stdout=subprocess.DEVNULL, start_new_session=True)
            try:
                wait(port, proc)
                time.sleep(0.4 * w if s == "react" else 0.02)
                load = ["taskset", "-c", ",".join(others), f"{where}/load", port, str(len(others)), conns]
                # (Node's compiler needs some thousand pages until it is at its best.)
                subprocess.run([*load, "3000" if s == "react" else "500", paths[0]], capture_output=True, check=True)
                spread(proc.pid, w)
                for path in paths:
                    page = body(port, path)
                    if size.setdefault((path, s), page) != page:
                        sys.exit(f"{s} {path}: another page than before")
                    before, own = cpu(proc.pid), os.times()
                    out = subprocess.run([*load, str(ms), path], capture_output=True, text=True)
                    after, own2 = cpu(proc.pid), os.times()
                    if out.returncode != 0:
                        sys.exit(f"{s} {path}: {out.stderr}")
                    f = [float(x) for x in out.stdout.split()][:4]
                    asked = f[0] * ms / 1e3
                    f += [1e6 * (after[k] - before[k]) / asked for k in range(2)]
                    f.append(100 * (own2[2] + own2[3] - own[2] - own[3]) / (ms / 1e3) / len(others))
                    got.setdefault((path, s, w), []).append(f)
            finally:
                os.killpg(proc.pid, signal.SIGKILL)
                proc.wait()
print(f"server on cores {cores}, generator on {others}, {conns} connections, {rounds} rounds of {ms} ms")
print("| path | server | bytes | workers | requests/s | p50 | p99 | p99.9 | user/req | sys/req | generator |")
print("|---|---|" + "---:|" * 9)
for path in paths:
    for s in servers:
        for w in workers:
            f = got[path, s, w]
            m = [statistics.median(x[k] for x in f) for k in range(7)]
            print(f"| {path} | {s} | {len(size[path, s]):,} | {w} | {max(x[0] for x in f):,.0f} ({m[0]:,.0f}, {min(x[0] for x in f):,.0f}) | "
                  + " | ".join(f"{x:,.0f}" for x in m[1:4]) + f" | {m[4]:.1f} | {m[5]:.1f} | {m[6]:.0f}% |")
