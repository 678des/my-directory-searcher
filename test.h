#pragma once
#include <filesystem>
#include <iostream>
#include <vector>
#include <string>

class DirectoryScanner
{
public:
    DirectoryScanner();
    ~DirectoryScanner();
    std::uintmax_t fileSizeCheck(const std::wstring &dir);
    void scan(const std::filesystem::path &dir, int deep_count, int max_depth = 1);
    void printFilesAndDirectories();

    std::vector<std::vector<std::filesystem::path>> files{1000};
    std::vector<std::vector<std::filesystem::path>> directories_dict{1000};
};