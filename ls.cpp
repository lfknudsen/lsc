#include <fcntl.h>      // for _setmode
#include <io.h>         // for _setmode
#include <stdio.h>      // for _fileno
#include <iostream>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;

int main(int argc, char** argv) {
	auto files = std::vector<fs::directory_entry>();
	auto dirs = std::vector<fs::directory_entry>();
	auto others = std::vector<fs::directory_entry>();
	for (fs::directory_entry entry : fs::directory_iterator(".")) {
		if (entry.is_regular_file()) {
			files.emplace_back(entry);
		}
		else if (entry.is_directory()) {
			dirs.emplace_back(entry);
		}
		else {
			others.emplace_back(entry);
		}
	}
#ifdef _WIN32
	_setmode(_fileno(stdout), _O_U16TEXT);
#endif
	wcout << "\033[94m";
	for (auto& dir : dirs) {
		wcout << dir.path() << "\n";
	}
	wcout << "\033[0m";
	for (auto& other : others) {
		wcout << other.path() << "\n";
	}
	for (auto& file : files) {
		auto str = wstring(file.path());
		wcout << str << "\n";
	}
}
