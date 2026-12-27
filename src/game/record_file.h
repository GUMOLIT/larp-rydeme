// The Dasher's record, kept beside the plugin. A crash while saving leaves the old file whole.
#pragma once
#include <windows.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "../rules/record.h"

class RecordFile {
public:
    explicit RecordFile(HMODULE module) {
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameW(module, path, MAX_PATH);
        path_ = std::filesystem::path(path).replace_extension(L".record.txt");
    }

    // FALSE only when there is a file and it can't be used; it is then kept under another name.
    bool load(dasher::Record& out) const {
        std::ifstream in(path_, std::ios::binary);
        if (!in) return true;
        const std::string text((std::istreambuf_iterator<char>(in)), {});
        in.close();
        if (dasher::load(text, out)) return true;
        MoveFileExW(path_.c_str(), (path_.wstring() + L".bad").c_str(), MOVEFILE_REPLACE_EXISTING);
        return false;
    }

    bool save(const dasher::Record& record) const {
        const std::wstring fresh = path_.wstring() + L".new";
        {
            std::ofstream out(std::filesystem::path(fresh), std::ios::binary | std::ios::trunc);
            out << dasher::save(record);
            if (!out.flush()) return false;
        }
        return MoveFileExW(fresh.c_str(), path_.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    }

private:
    std::filesystem::path path_;
};
