#include <filesystem>
#include <iostream>
#include <windows.h>
#include <vector>
#include <string>
#include "test.h"
#include <iomanip>

// コンストラクタ,デストラクタ
DirectoryScanner::DirectoryScanner() {
};
DirectoryScanner::~DirectoryScanner() {
};

// フォルダごとにファイルサイズを計算する関数
std::uintmax_t DirectoryScanner::fileSizeCheck(const std::wstring &dir)
{

    WIN32_FIND_DATAW fd;                                    // 1件分の情報の入れ物
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd); // dir\* で全件を対象にする
    if (h == INVALID_HANDLE_VALUE)
        return 0; // 開けない場合は0として扱う

    ULONGLONG total = 0;
    do
    {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") // 自分自身と親は飛ばす
            continue;

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
            continue; // リンクは辿らない

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            total += fileSizeCheck(dir + L"\\" + name); // フォルダなら中へ
        else
            total += (static_cast<ULONGLONG>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow; // ファイルならサイズを足す
    } while (FindNextFileW(h, &fd)); // 次があれば繰り返す

    FindClose(h);
    return total;
}

// ディレクトリをスキャンする関数
void DirectoryScanner::scan(const std::filesystem::path &dir, int deep_count, int max_depth)
{

    std::error_code ec;
    std::filesystem::directory_iterator it(dir, ec);

    if (ec)
    {
        // std::cerr << "skipされました\n";
        return;
    }

    for (std::filesystem::directory_iterator end; it != end;)
    {
        const std::filesystem::directory_entry &e = *it;
        std::error_code ec2;

        // もしディレクトリで、深さが指定した数より小さければさらに深くスキャンする
        if (e.is_directory(ec2) && !e.is_symlink(ec2) && deep_count < max_depth)
        {
            directories_dict[deep_count].push_back(e.path()); // ディレクトリを記録する
            // std::cout << std::string(deep_count * 2, ' ') << "[]"
            //           << e.path().filename() << "\n";
            scan(e.path(), deep_count + 1, max_depth); // 子フォルダへ(失敗しても親には影響しない)
        }
        // もしファイルならそのファイル名を取得する
        else if (e.is_regular_file(ec2))
        {
            // files[deep_count].push_back({e.path()}); // ファイルを記録する
            //   std::cout << e.path() << "\n";
            // std::cout << std::string(deep_count * 2, ' ') << "#"
            //           << e.path().filename() << "\n";
        }

        it.increment(ec2); // ++it の例外なし版
        if (ec2)
        {
            std::cerr << "skip rest of: " << dir.string() << "\n";
            break; // このフォルダの残りだけ諦める
        }
    }
}

// ファイルとディレクトリをcoutする関数
void DirectoryScanner::printFilesAndDirectories()
{

    std::cout << "\n";
    for (size_t depth = 0; depth < files.size(); ++depth)
    {
        // std::cout << "Depth " << depth << ":\n";
        for (const auto &file : files[depth])
        {
            std::cout << "  " << file << "\n";
        }
    }

    for (size_t depth = 0; depth < directories_dict.size(); ++depth)
    {
        // std::cout << "Depth " << depth << ":\n";
        for (const auto &dir : directories_dict[depth])
        {
            std::cout << "  " << dir.string() << "\n";
        }
    }
    std::cout << std::string(50, '-') << "\n";
}

int main()
{

    DirectoryScanner myScanner;

    std::cout << std::string(70, '=') << "\n";
    int max_depth = 1;
    std::string pathname = "C:\\UnityProjects";
    std::cout << "パス名入力 " << "例 【C:/】 \n";

    std::cout << ">> ";
    std::getline(std::cin, pathname);
    std::cout << "\n";

    myScanner.scan(pathname, 0, max_depth);

    std::cout << "【ディレクトリ】";
    myScanner.printFilesAndDirectories();

    std::cout << "【サイズ】\n";
    std::cout << pathname << " を計算しますか？ (y/n)\n";
    std::cout << ">> ";

    char choice;
    std::cin >> choice;

    if (choice == 'y' || choice == 'Y')
    {
        for (int i = 0; i < myScanner.directories_dict[0].size() + 3; ++i)
        {
            std::cout << "\r\033[2K";
        }
        std::cout << "\n";
        std::cout << "計算中...\n";
        std::vector<ULONGLONG> dir_sizes;
        for (const auto &dir : myScanner.directories_dict[0])
        {
            ULONGLONG size = myScanner.fileSizeCheck(std::wstring(dir.wstring()));

            dir_sizes.push_back(size);
            std::cout << std::fixed << std::setprecision(2) << size / (1024.0 * 1024 * 1024) << " GB" << " - " << dir.string() << "\n";
            std::cout << "\r\033[2K" << std::flush;
        }
        ULONGLONG size = myScanner.fileSizeCheck(std::wstring(pathname.begin(), pathname.end()));

        std::cout << "\n";

        std::cout << pathname << " 【合計】\n\n";
        std::cout << size << " bytes\n";
        std::cout << size / (1024.0 * 1024 * 1024) << " GB\n\n";
    }
    std::cout << std::string(70, '=') << "\n";

    std::cout << "もう一度(y/n)\n";
    std::cout << ">> ";
    std::cin >> choice;
    std::cout << std::string(5, '\n');
    if (choice == 'n' || choice == 'N')
    {
        std::cout << "終了します。\n";
    }

    return 0;
}

// 参考

// C++の日本語リファレンス
// https://cpprefjp.github.io/reference/filesystem/recursive_directory_iterator.html

// C++のhファイルとcppファイルの分け方で参考に
// https://frkz.jp/study/cpp/split-file

// エラー時の参考

// (式にはクラス型を使用する必要がありますが、型 "DirectoryScanner (*)()" が使用されていますC/C++(153))
// https://qiita.com/__poosuke/items/508f6293999e9053a445
// クラスを引数なしコンストラクタで初期化して使うときは()を書いてはいけないらしい。

//(default argument given for parameter 3 of 'void DirectoryScanner::scan(const std::filesystem::path&, int, int)' [-fpermissive])
// https://kaworu.jpn.org/kaworu/2010-12-08-1.php#google_vignette
// デフォルト引数はprototype宣言(.hで書いてるやつ)だけにするらしい

// 文字化け対策
// https://www.javadrive.jp/cstart/install/index10.html#google_vignette
// g++でコンパイルするときにg++ .\test.cpp -o test -fexec-charset=CP932という風に打つと治った