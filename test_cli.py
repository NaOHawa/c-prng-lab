"""Optional automated acceptance tests; the C program itself does not need Python."""
import collections
import pathlib
import re
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "prng").resolve()
base = ["--seed", "42", "--count", "10", "--min", "1", "--max", "6"]

def run(args):
    return subprocess.run([str(exe), *args], capture_output=True, text=True, timeout=20)

def values(args):
    p = run(args)
    assert p.returncode == 0, p.stderr
    assert all(re.fullmatch(r"-?\d+", x) for x in p.stdout.splitlines())
    return list(map(int, p.stdout.splitlines())), p

def reject(args):
    p = run(args)
    assert p.returncode != 0 and p.stderr and not p.stdout, (args,p)

def args(seed, count, lo, hi):
    return ["--seed", str(seed), "--count", str(count), "--min", str(lo), "--max", str(hi)]

a, p = values(base)
assert len(a) == 10 and all(1 <= x <= 6 for x in a) and not p.stderr
assert run(base).stdout == p.stdout
assert values(args(42,100,1,6))[0] != values(args(43,100,1,6))[0]
assert values(args(0,5,-3,-3))[0] == [-3]*5
assert values(args(4294967295,1,-1000000,1000000))[0][0] in range(-1000000,1000001)
assert run(["--help"]).returncode == 0 and "Usage:" in run(["--help"]).stdout

with tempfile.TemporaryDirectory() as temp:
    path = pathlib.Path(temp) / "result.txt"
    path.write_text("old data\n")
    r = run(args(42,100,-10,10)+["--output",str(path),"--stats"])
    nums = list(map(int,path.read_text().splitlines()))
    assert r.returncode == 0 and not r.stdout and len(nums) == 100
    assert all(-10 <= x <= 10 for x in nums)
    m = re.fullmatch(r"count=(\d+) min=(-?\d+) max=(-?\d+) mean=(-?\d+\.\d+)\s*",r.stderr)
    assert m and int(m[1]) == len(nums) and int(m[2]) == min(nums) and int(m[3]) == max(nums)
    assert abs(float(m[4])-sum(nums)/len(nums)) <= 1e-6
    reject(base+["--output",str(pathlib.Path(temp) / "nonexistent" / "file")])
    reject(base+["--output",temp])

for bad in [0,-1,1000001,"12abc","0x10","", "5abc","99999999999999999999999999999999"]:
    reject(args(0,bad,-3,-3))
for bad in [-1,"4294967296","abc","42x",""]:
    reject(args(bad,10,1,6))
for lo,hi in [(3,2),(-1000001,6),(1,1000001),("1abc",2)]:
    reject(args(42,10,lo,hi))
for bad in [[],base[:-1],base+["--count","2"],base+["--stats","--stats"],base+["--nonsense"],base+["--output"],base+["--output",""],base+["--help"]]:
    reject(bad)
# Argument order is flexible.
assert values(["--max","6","--count","10","--min","1","--seed","42"])[0] == a

for lo,hi in [(1,4),(-4,-1),(0,0)]:
    nums,p = values(args(42,7,lo,hi)+["--stats"])
    assert f"min={min(nums)} max={max(nums)}" in p.stderr

histogram = collections.Counter(values(args(42,60000,1,6))[0])
assert set(histogram) == set(range(1,7)) and sum(histogram.values()) == 60000
print("60,000-sample frequency:", dict(sorted(histogram.items())))
nums,_ = values(args(42,1000000,-1000000,1000000))
assert len(nums) == 1000000 and min(nums) >= -1000000 and max(nums) <= 1000000

if pathlib.Path("/dev/full").exists():
    reject(base+["--output","/dev/full"])
print("PASS: all CLI acceptance, boundary, and error tests")
