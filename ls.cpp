#include <iostream>
#include <filesystem>
#ifdef _WIN32
	#include <windows.h>
#endif

using namespace std;
namespace fs = std::filesystem;

struct DirEntry {
	size_t size;
	string name;
};

int main(int argc, char** argv) {
	auto files = vector<fs::directory_entry>();
	auto dirs = vector<DirEntry>();
	auto others = vector<fs::directory_entry>();
	for (fs::directory_entry entry : fs::directory_iterator(".")) {
		if (entry.is_regular_file()) {
			files.emplace_back(entry);
		}
		else if (entry.is_directory()) {
			dirs.emplace_back(DirEntry{0ull, entry.path().filename().u8string()});
		}
		else {
			others.emplace_back(entry);
		}
	}
	if (files.empty() && dirs.empty() && others.empty()) {
		cout << "Empty" << endl;
		return 0;
	}

#ifdef _WIN32
	SetConsoleOutputCP(65001);
#endif
	cout << "\033[94m";
	for (const auto& [size, name] : dirs) {
		cout << name << "\n";
	}
	cout << "\033[0m" << "\033[95m";
	for (auto& other : others) {
		cout << other.path().filename().u8string() << "\n";
	}
	cout << "\033[0m";
	for (auto& file : files) {
		cout << file.path().filename().u8string() << "\n";
	}
}
