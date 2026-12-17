"""Generate reproducible test files for the Huffman project.

Usage:  python test/make_testdata.py [real_text_file]
Creates test/data/ with the files used in the week 2 report. The random seed is
fixed, so everyone who runs this script gets byte-identical files.
If a real text file is given, it is cut/repeated to 1,000,000 bytes as text_real.txt.
"""
import os
import random
import sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data")
os.makedirs(OUT, exist_ok=True)
rng = random.Random(2026)
N = 1_000_000


def write(name, data):
    with open(os.path.join(OUT, name), "wb") as f:
        f.write(data)
    print(f"{name}: {len(data)} bytes")


write("abracadabra.txt", b"ABRACADABRA")
write("sample.txt", b"AAAAABBBCC")
write("single.txt", b"aaaa")
write("abab.txt", b"abab")
write("empty.txt", b"")
write("all256.bin", bytes(range(256)))

words = ("the of and to in is that it was for on are as with his they at be this from "
         "have or by one had not but what all were when we there can an your which their "
         "said if do will each about how up out them then she many some so these would "
         "other into has more her two like him see time could no make than first been "
         "its who now people my made over did down only way find use may water long little "
         "very after words called just where most know").split()
weights = [1.0 / (i + 1) for i in range(len(words))]
out, size = [], 0
while size < N:
    w = rng.choices(words, weights)[0]
    if rng.random() < 0.08:
        w = w.capitalize()
    w += rng.choice([" "] * 12 + [", ", ". ", "\n"])
    out.append(w)
    size += len(w)
write("text_synthetic.txt", "".join(out).encode()[:N])

if len(sys.argv) > 1:
    real = open(sys.argv[1], "rb").read()
    write("text_real.txt", (real * (N // max(1, len(real)) + 1))[:N])

write("repeat_abcd.bin", (b"ABCD" * (N // 4)))
write("random_1mb.bin", bytes(rng.randrange(256) for _ in range(N)))
write("skewed.bin", bytes([0]) * 990_000 + bytes(range(1, 101)) * 100)

a, b, fib = 1, 1, bytearray()
for s in range(20):
    fib += bytes([s]) * a
    a, b = b, a + b
write("fib20.bin", bytes(fib))
