#!/usr/bin/env bash
# Dijalankan dari $TOP sebelum build init_second_stage
echo "::group::Siapkan pohon untuk init_second_stage"

# 1. system/apex: sisakan proto; dari apexd hanya xsd apex-info-list
for d in system/apex/*/; do
  case "$d" in
    system/apex/proto/|system/apex/apexd/) ;;
    *) rm -rf "$d" ;;
  esac
done
if [ -f system/apex/apexd/ApexInfoList.xsd ]; then
  find system/apex/apexd -mindepth 1 -maxdepth 1 \
    ! -name ApexInfoList.xsd ! -name apex-info-list-api -exec rm -rf {} +
  cat > system/apex/apexd/Android.bp <<'EOF'
package {
    default_applicable_licenses: ["Android-Apache-2.0"],
}

xsd_config {
    name: "apex-info-list",
    srcs: ["ApexInfoList.xsd"],
    package_name: "com.android.apex",
    api_dir: "apex-info-list-api",
    gen_writer: true,
    root_elements: ["apex-info-list", "apex-info"],
}
EOF
  echo "apexd: dipangkas, tersisa:"; ls system/apex/apexd
else
  echo "PERINGATAN: system/apex/apexd/ApexInfoList.xsd tidak ada"
fi

# 2. stub libandroidicu (libxml2 statis di Android mematikan ICU)
mkdir -p external/icu/libandroidicu
echo 'int libandroidicu_stub;' > external/icu/libandroidicu/stub.c
cat > external/icu/libandroidicu/Android.bp <<'EOF'
cc_library_shared {
    name: "libandroidicu",
    srcs: ["stub.c"],
    host_supported: true,
    vendor_available: true,
    product_available: true,
    visibility: ["//visibility:public"],
}
EOF

# 3. libunwindstack tanpa dukungan DEX
python3 - <<'PY'
import re, difflib
p = "system/unwinding/libunwindstack/Android.bp"
try:
    o = open(p).read()
except OSError:
    print("PERINGATAN: %s tidak ada" % p); raise SystemExit
t = o.replace('"-DDEXFILE_SUPPORT"', '"-UDEXFILE_SUPPORT"')
t = re.sub(r'\s*"DexFile\.cpp",', '', t)
t = re.sub(r'\s*"libdexfile_support",?', '', t)
t = re.sub(r'\s*"libdexfile",?', '', t)
open(p, "w").write(t)
print("".join(list(difflib.unified_diff(o.splitlines(1), t.splitlines(1), "asli", "baru", n=1))[:80]))
PY
grep -n -i 'dexfile\|demangle' system/unwinding/libunwindstack/Android.bp | head -n 30


# 4. commons-cli-1.2 (dibutuhkan xsdc), dari Maven Central
D=prebuilts/misc/common/commons-cli
mkdir -p "$D"
curl -fsSL -o "$D/commons-cli-1.2.jar" \
  https://repo1.maven.org/maven2/commons-cli/commons-cli/1.2/commons-cli-1.2.jar
ls -l "$D/commons-cli-1.2.jar"
if [ "$(stat -c%s "$D/commons-cli-1.2.jar" 2>/dev/null || echo 0)" -gt 30000 ]; then
  cat > "$D/Android.bp" <<'EOF'
java_import_host {
    name: "commons-cli-1.2",
    jars: ["commons-cli-1.2.jar"],
    visibility: ["//visibility:public"],
}
EOF
else
  echo "PERINGATAN: commons-cli-1.2.jar gagal diunduh"
fi

echo "::endgroup::"
