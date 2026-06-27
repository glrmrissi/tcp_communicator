#pragma once
#include <fstream>
#include <string>
#include <cstdlib>
#include <limits.h>
#include <libgen.h>

namespace dotenv {
    inline std::string get_executable_dir() {
        char path[PATH_MAX];
        ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
        if (len == -1) return ".";
        path[len] = '\0';
        return std::string(dirname(path));
    }

    inline bool try_load(const std::string& filepath) {
        std::ifstream file(filepath);
        if (!file.is_open()) return false;

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;

            size_t delimiter_pos = line.find('=');
            if (delimiter_pos == std::string::npos) continue;

            std::string key = line.substr(0, delimiter_pos);
            std::string value = line.substr(delimiter_pos + 1);

            setenv(key.c_str(), value.c_str(), 1);
        }
        return true;
    }

    inline void init(const std::string& filename = ".env") {
        std::string exe_dir = get_executable_dir();

        if (try_load(filename)) return;
        if (try_load(exe_dir + "/" + filename)) return;
        try_load(exe_dir + "/../" + filename);
    }
}
