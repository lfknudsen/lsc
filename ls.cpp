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

static size_t compute_size(const string& dir) {
	size_t output = 0ull;
	for (fs::directory_entry entry : fs::directory_iterator(dir)) {
		if (entry.is_directory()) {
			output += compute_size(entry.path().u8string());
		}
		else {
			output += (size_t)entry.file_size();
		}
	}
	return output;
}

int main(int argc, char** argv) {
	try {
		auto files = vector<fs::directory_entry>();
		auto dirs = vector<DirEntry>();
		auto others = vector<fs::directory_entry>();
		for (fs::directory_entry entry : fs::directory_iterator(".")) {
			if (entry.is_regular_file()) {
				files.emplace_back(entry);
			}
			else if (entry.is_directory()) {
				dirs.emplace_back(DirEntry{compute_size(entry.path().u8string()), entry.path().filename().u8string()});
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
			cout << size << "\t\t" << name << "\n";
		}
		cout << "\033[0m" << "\033[95m";
		for (const auto& other : others) {
			cout << 0 << "\t\t" << other.path().filename().u8string() << "\n";
		}
		cout << "\033[0m";
		for (const auto& file : files) {
			cout << 0 << "\t\t" << file.path().filename().u8string() << "\n";
		}
	}
	catch (const std::exception& e) {
		cerr << "Error: " << e.what() << "\n";
		return 1;
	}
	return 0;
}
