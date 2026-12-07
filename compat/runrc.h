#pragma once
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <android-base/logging.h>

// Buat /dev/block/<nama> dari /sys/class/block/<nama>/dev bila belum ada (tunggu maks 5 detik).
static bool RunRcBuatNode(const std::string& jalur) {
    static const std::string awalan = "/dev/block/";
    if (jalur.compare(0, awalan.size(), awalan) != 0) return true;
    std::string nama = jalur.substr(awalan.size());
    if (nama.empty() || nama.find('/') != std::string::npos) return true;
    if (access(jalur.c_str(), F_OK) == 0) return true;

    mkdir("/dev/block", 0755);
    std::string sysfs = "/sys/class/block/" + nama + "/dev";
    for (int i = 0; i < 50; i++) {
        std::ifstream f(sysfs);
        unsigned maj, min;
        char c;
        if (f >> maj >> c >> min) {
            if (mknod(jalur.c_str(), S_IFBLK | 0600, makedev(maj, min)) == 0 || errno == EEXIST) {
                LOG(INFO) << "runrc: node " << jalur << " dibuat (" << maj << ":" << min << ")";
                return true;
            }
            PLOG(ERROR) << "runrc: mknod " << jalur;
            return false;
        }
        usleep(100 * 1000);
    }
    LOG(ERROR) << "runrc: " << sysfs << " tidak muncul";
    return false;
}

// Jalankan skrip rc minimal (mkdir, mount, exec).
// Berhenti dan mengembalikan false bila mkdir atau mount gagal.
// Kegagalan exec hanya dicatat (mis. seed cp tidak ada), eksekusi lanjut.
// Dry-run: RUNRC_KERING=1 (hanya mencatat, tidak mengubah sistem).
static bool RunRc(const char* file) {
    const char* k = getenv("RUNRC_KERING");
    bool kering = (k != nullptr && k[0] == '1');

    std::ifstream f(file);
    if (!f.is_open()) {
        LOG(ERROR) << "runrc: gagal membuka " << file;
        return false;
    }
    std::string line;
    int no = 0;
    while (std::getline(f, line)) {
        no++;
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::vector<std::string> a;
        std::string t;
        while (ss >> t) a.push_back(t);
        if (a.empty()) continue;

        if (a[0] == "mkdir" && a.size() >= 2) {
            mode_t mode = a.size() > 2 ? strtol(a[2].c_str(), nullptr, 8) : 0755;
            if (kering) { LOG(INFO) << "runrc[kering]: mkdir " << a[1]; continue; }
            if (mkdir(a[1].c_str(), mode) != 0 && errno != EEXIST) {
                PLOG(ERROR) << "runrc: mkdir " << a[1] << " (baris " << no << ")";
                return false;
            }
        } else if (a[0] == "mount" && a.size() >= 4) {
            unsigned long fl = 0;
            std::string data;
            if (a.size() >= 5) {
                std::istringstream os(a[4]);
                std::string o;
                while (std::getline(os, o, ',')) {
                    if (o == "bind") fl |= MS_BIND;
                    else if (o == "ro") fl |= MS_RDONLY;
                    else if (o == "noatime") fl |= MS_NOATIME;
                    else if (o == "nosuid") fl |= MS_NOSUID;
                    else if (o == "nodev") fl |= MS_NODEV;
                    else { if (!data.empty()) data += ","; data += o; }
                }
            }
            if (kering) { LOG(INFO) << "runrc[kering]: mount " << a[1] << " " << a[2] << " -> " << a[3]; continue; }
            if (!RunRcBuatNode(a[2])) return false;
            if (mount(a[2].c_str(), a[3].c_str(), a[1].c_str(), fl,
                      data.empty() ? nullptr : data.c_str()) != 0) {
                PLOG(ERROR) << "runrc: mount " << a[3] << " (baris " << no << ")";
                return false;
            }
        } else if (a[0] == "exec" && a.size() >= 2) {
            if (kering) { LOG(INFO) << "runrc[kering]: exec " << a[1]; continue; }
            pid_t p = fork();
            if (p == 0) {
                std::vector<char*> v;
                for (size_t i = 1; i < a.size(); i++) v.push_back(const_cast<char*>(a[i].c_str()));
                v.push_back(nullptr);
                execv(v[0], v.data());
                _exit(127);
            }
            if (p > 0) {
                int st = 0;
                waitpid(p, &st, 0);
                if (!WIFEXITED(st) || WEXITSTATUS(st) != 0)
                    LOG(ERROR) << "runrc: exec " << a[1] << " gagal (status " << st << ", baris " << no << ")";
            }
        } else {
            LOG(WARNING) << "runrc: baris " << no << " tidak dikenal: " << a[0];
        }
    }
    return true;
}
