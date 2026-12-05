"""Open every app on the board in every theme and watch for crashes (a reset, an abort, a panic) and for the internal RAM
left (the status log's "least"). Run in the IDF env with the board on the cable and the debug server stopped:
    python tools\\app_sweep.py [--secs 3] [--themes 0,1,2] [--only clock,timer]"""
import argparse, re, sys, time
import serial
from serial.tools import list_ports

APPS = ("care games tools phone settings clock timer stopwatch noise torch xo pong snake flight repeat ball eight coin "
        "dice maze notify music camera locate sound style bright eyes privacy bt").split()
BAD = re.compile(r"rst:0x|abort\(\)|Guru Meditation|Backtrace:|assert failed|Stack canary|LoadProhibited")
FREE = re.compile(r"internal=(\d+) \(least (\d+)")

ap = argparse.ArgumentParser()
ap.add_argument("--secs", type=float, default=3)
ap.add_argument("--themes", default="0,1,2")
ap.add_argument("--only", default="")
a = ap.parse_args()
apps = a.only.split(",") if a.only else APPS
port = next((p.device for p in sorted(list_ports.comports(), key=lambda p: p.device) if p.vid == 0x303A), None)
if not port:
    sys.exit("app_sweep: the board is not connected")
s = serial.Serial(port, 115200, timeout=0.1)
buf = ""


def send(c):
    s.write((c + "\n").encode())


def watch(secs):
    """read for secs; the bad lines seen and the last free/least internal RAM"""
    global buf
    bad, free = [], None
    end = time.time() + secs
    while time.time() < end:
        buf += s.read(4096).decode("utf-8", "replace")
        *lines, buf = buf.split("\n")
        for l in lines:
            if BAD.search(l):
                bad.append(l.strip())
            m = FREE.search(l)
            if m:
                free = (int(m.group(1)), int(m.group(2)))
    return bad, free


now = time.time()
send("time %d %d" % (now, time.localtime(now).tm_gmtoff // 60))
send("perf lit")
watch(1)
fails = 0
for th in a.themes.split(","):
    send("theme " + th)
    send("wake")
    watch(1.5)
    least = None
    for app in apps:
        send("open " + app)
        send("perf lit")
        bad, free = watch(a.secs)
        send("btn 1")  # back out the way a person does
        b2, f2 = watch(0.8)
        bad += b2
        free = f2 or free
        if free:
            least = free[1]
        tag = "CRASH" if bad else "ok"
        fails += bool(bad)
        print("theme %s  %-10s %-5s %s" % (th, app, tag, "internal %d least %d" % free if free else ""), flush=True)
        for l in bad[:6]:
            print("      " + l, flush=True)
        if bad:
            watch(6)  # let it boot again
            send("perf lit")
            send("theme " + th)
    print("theme %s done, least internal %s" % (th, least), flush=True)
send("theme 0")
send("open pip")
print("all ok" if not fails else "%d crashed" % fails)
sys.exit(1 if fails else 0)
