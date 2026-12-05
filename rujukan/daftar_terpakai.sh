#!/usr/bin/env bash
# Daftar isi repo yang benar-benar masuk ke init_first_stage.
# Dijalankan di runner setelah build, memakai out/ yang sudah ada.
# Semua berkas .bp ikut dihitung terpakai, karena Soong membaca semuanya.
set -u
export TOP="${TOP:-/home/runner/aosp}"
export WS="${GITHUB_WORKSPACE:-$PWD}"
cd "$TOP" || { echo "TOP tidak ada: $TOP"; exit 0; }

NINJA="prebuilts/build-tools/linux-x86/bin/ninja"
NJ=$(ls out/combined-*.ninja out/soong/build.*.ninja 2>/dev/null | head -n 1)
INIT=$(find out/soong/.intermediates/system/core/init/init_first_stage -path "*unstripped/init" -type f 2>/dev/null | head -n 1)

if [ -z "$NJ" ] || [ -z "$INIT" ]; then
  echo "::warning title=Daftar terpakai::file ninja atau binary init tidak ditemukan"
  exit 0
fi
echo "ninja: $NJ"
echo "init : $INIT"

"$NINJA" -f "$NJ" -t inputs "$INIT" 2>/dev/null | sort -u > /tmp/in_src.txt || true

grep -E '\.o$' /tmp/in_src.txt > /tmp/in_obj.txt || true
if [ -s /tmp/in_obj.txt ]; then
  xargs -a /tmp/in_obj.txt "$NINJA" -f "$NJ" -t deps 2>/dev/null \
    | grep -E '^    ' | sed 's/^ *//' | sort -u > /tmp/in_hdr.txt || true
else
  "$NINJA" -f "$NJ" -t deps 2>/dev/null \
    | grep -E '^    ' | sed 's/^ *//' | sort -u > /tmp/in_hdr.txt || true
fi
echo "masukan ninja: $(wc -l < /tmp/in_src.txt) berkas, header dari depfile: $(wc -l < /tmp/in_hdr.txt)"

python3 - <<'PY'
import os, subprocess

ws = os.environ["WS"]

def baca(p):
    try:
        return [l.strip() for l in open(p, errors="ignore")]
    except OSError:
        return []

tracked = subprocess.run(["git", "ls-files"], cwd=ws, capture_output=True, text=True).stdout.splitlines()
tracked = [t for t in tracked if not t.startswith((".github/", "rujukan/"))]
tracked_set = set(tracked)

terpakai = set()
for l in baca("/tmp/in_src.txt") + baca("/tmp/in_hdr.txt"):
    if l.startswith("./"):
        l = l[2:]
    if not l or l.startswith("/") or l.startswith("out/"):
        continue
    if l in tracked_set:
        terpakai.add(l)

dari_ninja = len(terpakai)

# Semua berkas .bp ikut: Soong membaca seluruh Android.bp yang ada di pohon
bp = set(t for t in tracked if t.endswith(".bp"))
terpakai |= bp

def induk(p):
    r = []
    d = os.path.dirname(p)
    while d:
        r.append(d)
        d = os.path.dirname(d)
    return r

dir_terpakai = set()
for f in terpakai:
    dir_terpakai.update(induk(f))

daftar = sorted(terpakai)

print("=== RINGKASAN ===")
print("berkas di repo (di luar .github dan rujukan): %d" % len(tracked))
print("terpakai dari ninja  : %d" % dari_ninja)
print("berkas .bp ditambahkan: %d" % len(bp))
print("berkas terpakai total: %d" % len(daftar))
print("berkas tidak terpakai: %d" % (len(tracked) - len(daftar)))

print("")
print("=== BEGIN BERKAS TERPAKAI (%d) ===" % len(daftar))
for f in daftar:
    print(f)
print("=== END BERKAS TERPAKAI ===")

semua_dir = {}
for t in tracked:
    for d in induk(t):
        semua_dir[d] = semua_dir.get(d, 0) + 1

tdk = []
for d, n in sorted(semua_dir.items()):
    if d in dir_terpakai:
        continue
    p = os.path.dirname(d)
    if p and p not in dir_terpakai:
        continue
    tdk.append((d, n))

print("")
print("=== BEGIN FOLDER TIDAK TERPAKAI SAMA SEKALI (%d) ===" % len(tdk))
for d, n in tdk:
    print("%6d  %s" % (n, d))
print("=== END FOLDER TIDAK TERPAKAI ===")

sisa = [t for t in tracked
        if t not in terpakai and os.path.dirname(t) in dir_terpakai]
print("")
print("=== BEGIN BERKAS TIDAK TERPAKAI DI FOLDER YANG TERPAKAI (%d, maks 400 ditampilkan) ===" % len(sisa))
for t in sisa[:400]:
    print(t)
if len(sisa) > 400:
    print("... dan %d berkas lagi" % (len(sisa) - 400))
print("=== END BERKAS TIDAK TERPAKAI DI FOLDER TERPAKAI ===")

with open("/tmp/terpakai.txt", "w") as fh:
    fh.write("\n".join(daftar) + "\n")
PY

{
  echo "### Isi repo yang terpakai untuk init"
  echo "- masukan ninja: $(wc -l < /tmp/in_src.txt) berkas"
  echo "- berkas repo terpakai (termasuk semua .bp): $(wc -l < /tmp/terpakai.txt)"
} >> "${GITHUB_STEP_SUMMARY:-/dev/null}"
