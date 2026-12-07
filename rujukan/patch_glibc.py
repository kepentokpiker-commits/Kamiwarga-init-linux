#!/usr/bin/env python3
# Tambalan sumber AOSP agar lolos glibc/libstdc++ (dijalankan di salinan CI).
import re, sys

top = sys.argv[1] if len(sys.argv) > 1 else "."


def tambal(path, fn, nama):
    p = top + "/" + path
    try:
        s = open(p).read()
    except OSError:
        print("::warning title=Tambalan::%s: berkas tidak ada: %s" % (nama, path))
        return
    t = fn(s)
    if t == s:
        print("::warning title=Tambalan::%s: tidak ada perubahan" % nama)
        return
    open(p, "w").write(t)
    print("tambalan ok: %s" % nama)


def prop_const(s):
    return re.sub(r"(operator\(\)\([^)]*prop_info[^)]*\))(\s*\{)", r"\1 const\2", s)


def strerror_xsi(s):
    if "__xpg_strerror_r" in s:
        return s
    s = s.replace("return strerror_r(errnum, buf, buflen);",
                  "return __xpg_strerror_r(errnum, buf, buflen);")
    return 'extern "C" int __xpg_strerror_r(int, char*, size_t);\n' + s


def basename_gnu(s):
    return s.replace("basename(tag)", "basename(const_cast<char*>(tag))")


tambal("system/libbase/properties.cpp", prop_const, "libbase properties const")
tambal("system/libbase/posix_strerror_r.cpp", strerror_xsi, "libbase strerror_r XSI")
tambal("system/logging/logwrapper/logwrap.cpp", basename_gnu, "logwrap basename")

def cutils_prop(s):
    return s.replace("#if __has_include(<sys/system_properties.h>)",
                     "#if 0  // glibc: tanpa properti bionic", 1)


tambal("system/core/libcutils/properties.cpp", cutils_prop, "libcutils property_list")

def waitprop_decl(s):
    return re.sub(r"#if defined\(__BIONIC__\)(\s*\n\s*bool WaitForProperty\()",
                  r"#if 1  // glibc: definisi di compat/waitprop.cpp\1", s, count=1)


tambal("system/libbase/include/android-base/properties.h", waitprop_decl, "libbase WaitForProperty decl")
