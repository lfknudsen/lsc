#include <iostream>
#include <filesystem>
#include <cstdint>
#ifdef _WIN32
	#include <windows.h>
#endif

using namespace std;
namespace fs = std::filesystem;

struct DirEntry {
	uintmax_t size;
	string name;
};

static void print_usage() {
	cout << "Usage: lsc [OPTIONS] [DIRECTORY]\n"
		 << "\n"
		 << "List directory contents with sizes.\n"
		 << "\n"
		 << "Options:\n"
		 << "  -h, --help    Show this help message and exit\n"
		 << "\n"
		 << "Arguments:\n"
		 << "  DIRECTORY     Directory to list (default: current directory)\n";
}

static uintmax_t compute_size(const string& dir) {
	uintmax_t output = 0ull;
	for (fs::directory_entry entry : fs::directory_iterator(dir)) {
		if (entry.is_symlink()) {
			continue;
		}
		if (entry.is_directory()) {
			output += compute_size(entry.path().u8string());
		}
		else {
			output += entry.file_size();
		}
	}
	return output;
}

int main(int argc, char** argv) {
	string dir = ".";
	for (int i = 1; i < argc; ++i) {
		string arg = argv[i];
		if (arg == "-h" || arg == "--help") {
			print_usage();
			return 0;
		}
		if (arg[0] == '-') {
			cerr << "Error: Unknown option: " << arg << "\n";
			print_usage();
			return 1;
		}
		dir = arg;
	}

	try {
		vector<DirEntry> files{};
		vector<DirEntry> dirs{};
		vector<DirEntry> others{};
		for (fs::directory_entry entry : fs::directory_iterator(dir)) {
			if (entry.is_regular_file()) {
				files.push_back({entry.file_size(), entry.path().filename().u8string()});
			}
			else if (entry.is_directory()) {
				dirs.push_back({compute_size(entry.path().u8string()), entry.path().filename().u8string()});
			}
			else {
				others.push_back({entry.file_size(), entry.path().filename().u8string()});
			}
		}
		if (files.empty() && dirs.empty() && others.empty()) {
			cout << "Empty" << endl;
			return 0;
		}

#ifdef _WIN32
		SetConsoleOutputCP(65001);
		{
			HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
			DWORD mode;
			if (GetConsoleMode(hOut, &mode)) {
				mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
				SetConsoleMode(hOut, mode);
			}
		}
#endif
		cout << "\033[94m";
		for (const auto& [size, name] : dirs) {
			cout << size << "\t\t" << name << "\n";
		}
		cout << "\033[0m" << "\033[95m";
		for (const auto& [size, name] : others) {
			cout << size << "\t\t" << name << "\n";
		}
		cout << "\033[0m";
		for (const auto& [size, name] : files) {
			cout << size << "\t\t" << name << "\n";
		}
	}
	catch (const std::exception& e) {
		cerr << "Error: " << e.what() << "\n";
		return 1;
	}
	return 0;
}
