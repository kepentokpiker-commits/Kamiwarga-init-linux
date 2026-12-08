#pragma once
#include <stdlib.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <android-base/logging.h>

static void RunRc(const char* file) {
    std::ifstream f(file);
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::vector<std::string> a;
        std::string t;
        while (ss >> t) a.push_back(t);
        if (a.empty()) continue;
        if (a[0] == "mkdir" && a.size() >= 2) {
            mkdir(a[1].c_str(), a.size() > 2 ? strtol(a[2].c_str(), nullptr, 8) : 0755);
        } else if (a[0] == "mount" && a.size() >= 5) {
            unsigned long fl = 0;
            std::string data;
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
            if (mount(a[2].c_str(), a[3].c_str(), a[1].c_str(), fl,
                      data.empty() ? nullptr : data.c_str()) != 0)
                PLOG(ERROR) << "mount " << a[3];
        } else if (a[0] == "exec" && a.size() >= 2) {
            pid_t p = fork();
            if (p == 0) {
                std::vector<char*> v;
                for (size_t i = 1; i < a.size(); i++) v.push_back(const_cast<char*>(a[i].c_str()));
                v.push_back(nullptr);
                execv(v[0], v.data());
                _exit(127);
            }
            if (p > 0) waitpid(p, nullptr, 0);
        }
    }
}
