import re, sys
p = sys.argv[1]
dry = len(sys.argv) > 2 and sys.argv[2] == "--dry"
t = open(p).read()
n_inc = t.count("#include <unwindstack/AndroidUnwinder.h>")
t2 = t.replace("#include <unwindstack/AndroidUnwinder.h>\n", "")
pat = re.compile(
    r'[ \t]*unwindstack::AndroidLocalUnwinder unwinder;\n'
    r'[ \t]*unwindstack::AndroidUnwinderData data;\n'
    r'[ \t]*if \(!unwinder\.Unwind\(data\)\) \{\n.*?\n[ \t]*\}\n'
    r'[ \t]*for \(const auto& frame : data\.frames\) \{\n.*?\n[ \t]*\}\n', re.S)
t2, c = pat.subn('    // blok backtrace dibuang oleh workflow\n', t2)
left = t2.count("unwindstack")
print("reboot_utils.cpp: include dibuang: %d, blok dibuang: %d, sisa kata unwindstack: %d" % (n_inc, c, left))
if left or c != 1:
    print("::warning title=reboot_utils::patch tidak sempurna, periksa baris di atas")
if not dry:
    open(p, "w").write(t2)
