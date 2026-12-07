#!/usr/bin/env python3
# rujukan/bp2ninja.py
# Membaca Android.bp dan menghasilkan build.ninja untuk init_first_stage terhadap
# glibc aarch64 (Clang lintas arsitektur), tanpa Soong.
#
# Yang ditangani : defaults, variabel Blueprint (=, +=), select(arch()/os()),
#                  blok target host/linux/..., arch.arm64, filegroup, glob srcs,
#                  file .proto (lewat protoc), export_include_dirs, dependensi transitif.
# Yang belum     : genrule, aidl, sysprop, logtags, rust (dicatat di laporan).
#
# Pakai (dari akar repo):
#   python3 rujukan/bp2ninja.py --top . --cc "clang ..." --cxx "clang++ ..." \
#       --extra-src sepolicy_muat.c --compat-dir compat
import argparse
import glob
import os
import re
import shlex
import sys

TOKEN = re.compile(r'''
    (?P<ws>\s+)
  | (?P<komen>//[^\n]*|/\*.*?\*/)
  | (?P<str>"(?:\\.|[^"\\])*"|`[^`]*`)
  | (?P<num>-?\d+)
  | (?P<id>[A-Za-z_][A-Za-z0-9_]*)
  | (?P<sim>\+=|[{}\[\]():,=+])
''', re.X | re.S)

ESC = {"n": "\n", "t": "\t", "r": "\r"}

TARGET_OK = ("host", "linux", "linux_glibc", "host_linux", "not_windows", "glibc", "host_glibc")
KECUALI = ("target", "arch", "multilib", "product_variables", "soong_config_variables",
           "debuggable", "eng", "release_config_variables")
ALIAS = {"libcrypto": "libcrypto_static", "libssl": "libssl_static"}
ABAIKAN = {"libchrome"}
SKIP_BAWAAN = ("libselinux", "libsepol", "libunwindstack_no_dex", "libc++", "libc++_static",
               "libc++abi", "libc", "libm", "libdl", "libpthread", "libstdc++",
               "crtbegin_static", "crtend_android", "libc_headers", "libc_llndk_headers")
DEP_KUNCI = ("static_libs", "whole_static_libs", "shared_libs", "header_libs",
             "export_static_lib_headers", "export_shared_lib_headers",
             "export_header_lib_headers")
FLAG_GLOBAL = ["-O2", "-ffunction-sections", "-fdata-sections", "-D_GNU_SOURCE", "-w",
               "-include", "compat/bionic_compat.h", "-idirafter", "/usr/include"]
FLAG_GLOBAL += ["-DARMV8_OS_LINUX"]  # zlib: cpu_check_features (blok target tidak terbaca)
INC_GLOBAL = ["compat", "selinux/libselinux/include", "selinux/libsepol/include", "system/core/libutils/include", "system/core/libsystem/include"]


def unq(s):
    if s.startswith("`"):
        return s[1:-1]
    return re.sub(r"\\(.)", lambda m: ESC.get(m.group(1), m.group(1)), s[1:-1])


def merge(a, b):
    r = dict(a)
    for k, v in b.items():
        x = r.get(k)
        if isinstance(x, dict) and isinstance(v, dict):
            r[k] = merge(x, v)
        elif isinstance(x, list) and isinstance(v, list):
            r[k] = x + v
        else:
            r[k] = v
    return r


def daftar(p, k):
    v = p.get(k)
    if isinstance(v, list):
        return [x for x in v if isinstance(x, str)]
    return []


class Parser:
    def __init__(self, teks):
        self.t = []
        pos = 0
        n = len(teks)
        while pos < n:
            m = TOKEN.match(teks, pos)
            if not m:
                pos += 1
                continue
            pos = m.end()
            k = m.lastgroup
            if k in ("ws", "komen"):
                continue
            self.t.append((k, m.group(k)))
        self.i = 0

    def peek(self):
        return self.t[self.i] if self.i < len(self.t) else (None, None)

    def nxt(self):
        x = self.peek()
        self.i += 1
        return x

    def lewati_kurung(self):
        depth = 1
        while self.i < len(self.t) and depth:
            k, v = self.nxt()
            if k == "sim":
                if v == "(":
                    depth += 1
                elif v == ")":
                    depth -= 1

    def arsip(self):
        hasil = []
        while self.i < len(self.t):
            k, v = self.nxt()
            if k != "id":
                continue
            k2, v2 = self.peek()
            if k2 == "sim" and v2 in ("=", "+="):
                self.i += 1
                hasil.append(("var", v, v2, self.expr()))
            elif k2 == "sim" and v2 == "{":
                self.i += 1
                hasil.append(("mod", v, self.peta()))
        return hasil

    def peta(self):
        d = {}
        while self.i < len(self.t):
            k, v = self.peek()
            if k == "sim" and v == "}":
                self.i += 1
                break
            if k == "sim" and v == ",":
                self.i += 1
                continue
            if k in ("id", "str") or (k == "sim" and v == "("):
                self.i += 1
                if k == "sim":
                    self.lewati_kurung()
                    kunci = "(tuple)"
                elif k == "str":
                    kunci = unq(v)
                else:
                    kunci = v
                k2, v2 = self.peek()
                if k2 == "sim" and v2 == ":":
                    self.i += 1
                    d[kunci] = self.expr()
                continue
            self.i += 1
        return d

    def expr(self):
        kiri = self.atom()
        while True:
            k, v = self.peek()
            if k == "sim" and v == "+":
                self.i += 1
                kiri = ("add", kiri, self.atom())
            else:
                break
        return kiri

    def atom(self):
        k, v = self.nxt()
        if k == "str":
            return ("s", unq(v))
        if k == "num":
            return ("n", int(v))
        if k == "id":
            if v in ("true", "false"):
                return ("b", v == "true")
            k2, v2 = self.peek()
            if k2 == "sim" and v2 == "(":
                self.i += 1
                args = []
                while self.i < len(self.t):
                    k3, v3 = self.peek()
                    if k3 == "sim" and v3 == ")":
                        self.i += 1
                        break
                    if k3 == "sim" and v3 == ",":
                        self.i += 1
                        continue
                    args.append(self.expr())
                return ("call", v, args)
            return ("ref", v)
        if k == "sim" and v == "[":
            item = []
            while self.i < len(self.t):
                k3, v3 = self.peek()
                if k3 == "sim" and v3 == "]":
                    self.i += 1
                    break
                if k3 == "sim" and v3 == ",":
                    self.i += 1
                    continue
                item.append(self.expr())
            return ("list", item)
        if k == "sim" and v == "{":
            return ("map", self.peta())
        if k == "sim" and v == "(":
            e = self.expr()
            self.lewati_kurung()
            return e
        return ("s", "")


class Dunia:
    PREF = ("cc_library_static", "cc_library", "cc_library_shared", "cc_library_headers",
            "cc_binary", "cc_object", "filegroup", "cc_defaults")

    def __init__(self):
        self.vars_raw = {}
        self.vars = {}
        self.mods = {}
        self.dimuat = set()
        self.gagal = []
        self.cache_eff = {}
        self.defaults_hilang = set()
        self.selects = 0

    def muat(self, top, rel):
        if rel in self.dimuat:
            return
        self.dimuat.add(rel)
        try:
            teks = open(os.path.join(top, rel), errors="ignore").read()
            item = Parser(teks).arsip()
        except Exception as e:
            self.gagal.append("%s: %s" % (rel, e))
            return
        d = os.path.dirname(rel)
        for it in item:
            if it[0] == "var":
                self.vars_raw.setdefault(it[1], []).append((it[2], it[3]))
                if it[1] == "build" and it[3][0] == "list":
                    for x in it[3][1]:
                        if x[0] == "s":
                            self.muat(top, os.path.normpath(os.path.join(d, x[1])))
            else:
                n = it[2].get("name")
                if n and n[0] == "s":
                    self.mods.setdefault(n[1], []).append((it[1], it[2], d))

    def var(self, nama, stack=()):
        if nama in self.vars:
            return self.vars[nama]
        if nama in stack or nama not in self.vars_raw:
            return None
        nilai = None
        for op, e in self.vars_raw[nama]:
            v = self.ev(e, stack + (nama,))
            nilai = v if (op == "=" or nilai is None) else self.tambah(nilai, v)
        self.vars[nama] = nilai
        return nilai

    def tambah(self, a, b):
        if a is None:
            return b
        if b is None:
            return a
        if isinstance(a, list) and isinstance(b, list):
            return a + b
        if isinstance(a, str) and isinstance(b, str):
            return a + b
        if isinstance(a, dict) and isinstance(b, dict):
            return merge(a, b)
        return b

    def ev(self, e, stack=()):
        t = e[0]
        if t in ("s", "n", "b"):
            return e[1]
        if t == "ref":
            return None if e[1] == "unset" else self.var(e[1], stack)
        if t == "list":
            hasil = []
            for x in e[1]:
                v = self.ev(x, stack)
                if isinstance(v, list):
                    hasil += v
                elif v is not None:
                    hasil.append(v)
            return hasil
        if t == "map":
            return {k: self.ev(v, stack) for k, v in e[1].items()}
        if t == "add":
            return self.tambah(self.ev(e[1], stack), self.ev(e[2], stack))
        if t == "call":
            return self.panggil(e, stack)
        return None

    def panggil(self, e, stack):
        nama, args = e[1], e[2]
        if nama != "select" or len(args) < 2 or args[-1][0] != "map":
            return None
        self.selects += 1
        tabel = args[-1][1]
        kond = args[0]
        kandidat = []
        if kond[0] == "call" and kond[1] == "arch":
            kandidat = ["arm64"]
        elif kond[0] == "call" and kond[1] == "os":
            kandidat = ["linux_glibc", "linux", "host"]
        pilih = None
        for c in kandidat:
            if c in tabel:
                pilih = tabel[c]
                break
        if pilih is None and "default" in tabel:
            pilih = tabel["default"]
        if pilih is None and tabel:
            pilih = tabel[list(tabel.keys())[0]]
        return self.ev(pilih, stack) if pilih is not None else None

    def cari(self, nama, defaults=False):
        rek = self.mods.get(nama, [])
        if defaults:
            for r in rek:
                if r[0].endswith("_defaults"):
                    return r
            return rek[0] if rek else None
        for pref in self.PREF:
            for r in rek:
                if r[0] == pref:
                    return r
        return None

    def eff(self, rek, dalam=()):
        kunci = id(rek)
        if kunci in self.cache_eff:
            return self.cache_eff[kunci]
        props = self.ev(("map", rek[1]))
        hasil = {}
        df = props.get("defaults")
        for nama in (df if isinstance(df, list) else []):
            if not isinstance(nama, str) or nama in dalam:
                continue
            r2 = self.cari(nama, defaults=True)
            if r2 is None:
                self.defaults_hilang.add(nama)
                continue
            hasil = merge(hasil, self.eff(r2, dalam + (nama,)))
        hasil = merge(hasil, props)
        self.cache_eff[kunci] = hasil
        return hasil


def pilih_target(p, android):
    r = {k: v for k, v in p.items() if k not in KECUALI}
    t = p.get("target") if isinstance(p.get("target"), dict) else {}
    for k in list(TARGET_OK) + (["android"] if android else []):
        if isinstance(t.get(k), dict):
            r = merge(r, t[k])
    a = p.get("arch") if isinstance(p.get("arch"), dict) else {}
    if isinstance(a.get("arm64"), dict):
        r = merge(r, a["arm64"])
    ml = p.get("multilib") if isinstance(p.get("multilib"), dict) else {}
    if isinstance(ml.get("lib64"), dict):
        r = merge(r, ml["lib64"])
    return r


def perluas(top, base, pola):
    hasil = []
    if any(c in pola for c in "*?["):
        for x in sorted(glob.glob(os.path.join(top, base, pola), recursive=True)):
            if os.path.isfile(x):
                hasil.append(os.path.relpath(x, top))
    else:
        hasil.append(os.path.normpath(os.path.join(base, pola)))
    return hasil


def kumpul_src(dunia, top, d, p, m):
    hasil = []
    for s in daftar(p, "srcs"):
        if s.startswith(":") or s.startswith("//"):
            rek = dunia.cari(s.split(":")[-1])
            if rek is not None and rek[0] == "filegroup":
                for fs in daftar(dunia.eff(rek), "srcs"):
                    hasil += perluas(top, rek[2], fs)
            else:
                m["belum"].append(s)
            continue
        hasil += perluas(top, d, s)
    ex = set()
    for s in daftar(p, "exclude_srcs"):
        ex.update(perluas(top, d, s))
    out = []
    for s in hasil:
        if s in ex:
            continue
        if not os.path.exists(os.path.join(top, s)):
            m["hilang"].append(s)
            continue
        if s not in out:
            out.append(s)
    return out


def saring(flags):
    hasil = []
    tolak = ("-fsanitize", "-flto", "-fprofile", "-fcoverage", "-fno-lto", "-fuse-ld",
             "-fstack-protector", "-fdebug", "-fxray", "-fcs-", "-fsplit", "-fwhole",
             "-fmacro-prefix", "-fno-rtti")
    for f in flags:
        if f.startswith(("-D", "-U", "-f")) and not f.startswith(tolak):
            hasil.append(f)
    return hasil


def siapkan(dunia, top, nama, rek, android):
    p = pilih_target(dunia.eff(rek), nama in android)
    d = rek[2]
    m = {"nama": nama, "tipe": rek[0], "dir": d, "belum": [], "hilang": [], "tak_didukung": [],
         "srcs": [], "proto": []}
    for s in kumpul_src(dunia, top, d, p, m):
        e = os.path.splitext(s)[1].lower()
        if e in (".c", ".cc", ".cpp", ".cxx", ".s"):
            m["srcs"].append(s)
        elif e == ".proto":
            m["proto"].append(s)
        else:
            m["tak_didukung"].append(s)
    m["exports"] = [os.path.normpath(os.path.join(d, x))
                    for x in daftar(p, "export_include_dirs") + daftar(p, "export_system_include_dirs")]
    m["lokal"] = [os.path.normpath(os.path.join(d, x)) for x in daftar(p, "local_include_dirs")]
    m["inc_top"] = [os.path.normpath(x) for x in daftar(p, "include_dirs")]
    dep = []
    for k in DEP_KUNCI:
        dep += daftar(p, k)
    m["dep"] = [ALIAS.get(x, x) for x in dep if x not in ABAIKAN]
    m["whole"] = [ALIAS.get(x, x) for x in daftar(p, "whole_static_libs")]
    m["cflags"] = daftar(p, "cflags")
    m["cppflags"] = daftar(p, "cppflags")
    m["conlyflags"] = daftar(p, "conlyflags")
    m["cpp_std"] = p.get("cpp_std")
    m["c_std"] = p.get("c_std")
    return m


def flag_modul(m, bahasa):
    if bahasa == "c":
        s = m["c_std"]
        std = s if isinstance(s, str) and s not in ("experimental", "default") else "gnu17"
        ekstra = m["cflags"] + m["conlyflags"]
    else:
        s = m["cpp_std"]
        std = s if isinstance(s, str) and s not in ("experimental", "default") else "gnu++20"
        ekstra = m["cflags"] + m["cppflags"]
    return ["-std=" + std] + saring(ekstra)


def esc(s):
    return s.replace("$", "$$")


def unik(lst):
    hasil = []
    for x in lst:
        if x and x not in hasil:
            hasil.append(x)
    return hasil


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--top", default=".")
    ap.add_argument("--root", default="init_first_stage")
    ap.add_argument("--out", default="out/glibc")
    ap.add_argument("--cc", required=True)
    ap.add_argument("--cxx", required=True)
    ap.add_argument("--ar", default="aarch64-linux-gnu-ar")
    ap.add_argument("--protoc", default="protoc")
    ap.add_argument("--android", default="", help="modul yang ikut blok target.android (pisah koma)")
    ap.add_argument("--skip", default="", help="modul tambahan yang dilewati (pisah koma)")
    ap.add_argument("--extra-src", action="append", default=[])
    ap.add_argument("--extra-inc", action="append", default=[])
    ap.add_argument("--compat-dir", default="")
    ap.add_argument("--link-extra", default="")
    a = ap.parse_args()

    top = os.path.abspath(a.top)
    os.chdir(top)
    out = a.out
    skip = set(SKIP_BAWAAN) | set(x for x in a.skip.split(",") if x)
    android = set(x for x in a.android.split(",") if x)

    dunia = Dunia()
    for akar in ("system", "external", "bootable", "packages"):
        for dp, ds, fs in os.walk(os.path.join(top, akar)):
            ds[:] = [x for x in ds if x != ".git"]
            if "Android.bp" in fs:
                dunia.muat(top, os.path.relpath(os.path.join(dp, "Android.bp"), top))

    root_rek = dunia.cari(a.root)
    if root_rek is None:
        print("modul %s tidak ditemukan di Android.bp" % a.root)
        sys.exit(1)

    modul = {}
    hilang_modul = []
    antri = [a.root]
    while antri:
        n = antri.pop()
        n = ALIAS.get(n, n)
        if n in modul or n in skip:
            continue
        rek = dunia.cari(n)
        if rek is None:
            hilang_modul.append(n)
            modul[n] = None
            continue
        m = siapkan(dunia, top, n, rek, android)
        modul[n] = m
        antri += m["dep"]

    def eks_trans(n):
        hasil = []
        seen = set()
        stack = [n]
        while stack:
            x = stack.pop()
            if x in seen:
                continue
            seen.add(x)
            mm = modul.get(x)
            if not mm:
                continue
            hasil += mm["exports"]
            stack += mm["dep"]
        return hasil

    # sumber tambahan (compat dan sepolicy_muat) sebagai pseudo-modul
    extra = list(a.extra_src)
    if a.compat_dir:
        extra += sorted(os.path.relpath(x, top)
                        for pat in ("*.c", "*.cpp")
                        for x in glob.glob(os.path.join(top, a.compat_dir, pat)))
    kompat = {"nama": "compat", "tipe": "objek", "dir": a.compat_dir or ".", "belum": [], "hilang": [],
              "tak_didukung": [], "srcs": [x for x in extra if os.path.exists(x)], "proto": [],
              "exports": [], "lokal": [], "inc_top": [], "dep": [], "whole": [], "cflags": [],
              "cppflags": [], "conlyflags": [], "cpp_std": None, "c_std": None}
    modul["compat"] = kompat

    # lokasi hasil protoc
    gen_inc = []
    for n, m in modul.items():
        if m and m["proto"]:
            gen_inc += ["%s/gen/%s/r1" % (out, n), "%s/gen/%s/r2" % (out, n)]
    g_inc = INC_GLOBAL + a.extra_inc

    L = []
    L.append("cc = " + esc(a.cc))
    L.append("cxx = " + esc(a.cxx))
    L.append("ar = " + esc(a.ar))
    L.append("protoc = " + esc(a.protoc))
    L.append("rule cc\n  command = $cc $flags -MD -MF $out.d -c $in -o $out\n  depfile = $out.d\n  deps = gcc\n  description = CC $in")
    L.append("rule cxx\n  command = $cxx $flags -MD -MF $out.d -c $in -o $out\n  depfile = $out.d\n  deps = gcc\n  description = CXX $in")
    L.append("rule ar\n  command = rm -f $out && $ar rcs $out $in\n  description = AR $out")
    L.append("rule protoc\n  command = mkdir -p $outdir && $protoc -I$root --cpp_out=lite:$outdir $in\n  description = PROTOC $in")
    L.append("rule link\n  command = $cxx -static -Wl,--gc-sections -o $out $in $libs\n  description = LINK $out")

    objs = {}
    arsip = []
    for n, m in sorted(modul.items()):
        if not m:
            continue
        inc = unik([m["dir"]] + m["lokal"] + m["inc_top"] + m["exports"] + eks_trans(n) + g_inc + gen_inc)
        incf = " ".join(shlex.quote("-I" + x) for x in inc)
        daftar_obj = []
        srcs = list(m["srcs"])
        for s in m["proto"]:
            for sufiks, root in (("r1", m["dir"]), ("r2", os.path.dirname(m["dir"]) or ".")):
                rel = os.path.relpath(s, root)
                dasar = rel[:-len(".proto")]
                outdir = "%s/gen/%s/%s" % (out, n, sufiks)
                L.append("build %s/%s.pb.cc %s/%s.pb.h: protoc %s\n  root = %s\n  outdir = %s" %
                         (outdir, dasar, outdir, dasar, s, shlex.quote(root), outdir))
                if sufiks == "r1":
                    srcs.append("%s/%s.pb.cc" % (outdir, dasar))
        for s in srcs:
            e = os.path.splitext(s)[1].lower()
            bahasa = "c" if e in (".c", ".s") else "cpp"
            regla = "cc" if bahasa == "c" else "cxx"
            o = "%s/obj/%s/%s.o" % (out, n, s.replace("/", "__"))
            fl = " ".join(shlex.quote(x) for x in FLAG_GLOBAL + flag_modul(m, bahasa)) + " " + incf
            L.append("build %s: %s %s\n  flags = %s" % (o, regla, s, esc(fl)))
            daftar_obj.append(o)
        objs[n] = daftar_obj
        if daftar_obj and n not in (a.root, "compat"):
            lib = "%s/lib/%s.a" % (out, n)
            L.append("build %s: ar %s" % (lib, " ".join(daftar_obj)))
            arsip.append((n, lib))

    whole = set()
    for m in modul.values():
        if m:
            whole.update(m["whole"])
    normal = [l for n, l in arsip if n not in whole]
    utuh = [l for n, l in arsip if n in whole]
    libs = "-Wl,--start-group " + " ".join(normal) + " -Wl,--end-group"
    if utuh:
        libs = "-Wl,--whole-archive " + " ".join(utuh) + " -Wl,--no-whole-archive " + libs
    libs += " " + a.link_extra + " -lpthread -ldl -lm"
    kompat_obj = objs.get("compat", [])
    tahap2 = [o for o in kompat_obj if "init_tahap2" in o]
    inti = objs.get(a.root, []) + [o for o in kompat_obj if o not in tahap2]
    L.append("build %s/init_first_stage: link %s | %s\n  libs = %s" %
             (out, " ".join(inti), " ".join(l for _, l in arsip), esc(libs)))
    if tahap2:
        L.append("build %s/init_tahap2: link %s | %s\n  libs = %s" %
                 (out, " ".join(kompat_obj), " ".join(l for _, l in arsip), esc(libs)))
    L.append("build libs: phony " + " ".join(l for _, l in arsip))
    L.append("build init_objs: phony " + " ".join(inti))
    L.append("default libs init_objs")

    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "build.ninja"), "w") as f:
        f.write("\n".join(L) + "\n")

    ada = [m for m in modul.values() if m]
    print("=== bp2ninja ===")
    print("berkas .bp dimuat       : %d (gagal parse: %d)" % (len(dunia.dimuat), len(dunia.gagal)))
    print("select() dievaluasi     : %d" % dunia.selects)
    print("modul dalam closure     : %d" % len(ada))
    print("sumber dikompilasi      : %d" % sum(len(v) for v in objs.values()))
    print("pustaka (arsip)         : %d" % len(arsip))
    print("ditulis                 : %s/build.ninja" % out)
    for x in dunia.gagal[:10]:
        print("GAGAL PARSE: " + x)
    if hilang_modul:
        print("\n=== MODUL TIDAK DITEMUKAN (%d) ===" % len(hilang_modul))
        print(", ".join(sorted(set(hilang_modul))))
    if dunia.defaults_hilang:
        print("\n=== DEFAULTS TIDAK DITEMUKAN ===")
        print(", ".join(sorted(dunia.defaults_hilang)))
    print("\n=== PER MODUL: sumber, hilang, belum didukung ===")
    for m in sorted(ada, key=lambda x: x["nama"]):
        sisa = []
        if m["hilang"]:
            sisa.append("hilang=%d" % len(m["hilang"]))
        if m["belum"]:
            sisa.append("belum=%s" % ",".join(m["belum"][:4]))
        if m["tak_didukung"]:
            sisa.append("takdukung=%s" % ",".join(os.path.basename(x) for x in m["tak_didukung"][:4]))
        print("%-28s srcs=%-4d proto=%-2d %s" % (m["nama"], len(m["srcs"]), len(m["proto"]), " ".join(sisa)))
    sumber_hilang = []
    for m in ada:
        for s in m["hilang"]:
            sumber_hilang.append(s)
    if sumber_hilang:
        print("\n=== SUMBER YANG DIRUJUK TAPI TIDAK ADA DI BRANCH (30 pertama) ===")
        for s in sumber_hilang[:30]:
            print("  " + s)


if __name__ == "__main__":
    main()
