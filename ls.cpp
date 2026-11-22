#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <future>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#ifdef _WIN32
	#include <windows.h>
#endif

using namespace std;
namespace fs = std::filesystem;

#ifdef LS_TEST
	#define LS_API
#else
	#define LS_API static
#endif

struct DirEntry {
	uintmax_t size;
	string name;
	bool operator<(const DirEntry& other) const { return name < other.name; }
};

LS_API void print_usage(ostream& out = cout) {
	out << "Usage: lsc [OPTIONS] [DIRECTORY...]\n"
		 << "\n"
		 << "List directory contents with sizes.\n"
		 << "\n"
		 << "Options:\n"
		 << "  -h, --help    Show this help message and exit\n"
		 << "\n"
		 << "Arguments:\n"
		 << "  DIRECTORY     Directories to list (default: current directory)\n";
}

LS_API uintmax_t compute_size(const string& dir) {
	uintmax_t total_size = 0ull;
	vector<string> subdirs;
	// First pass: sum file sizes and collect subdirectory paths
	for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
		if (entry.is_symlink()) {
			continue;
		}
		if (entry.is_directory()) {
			subdirs.emplace_back(entry.path().u8string());
		}
		else {
			total_size += entry.file_size();
		}
	}
	// A single subdirectory is processed sequentially to avoid thread overhead
	if (subdirs.size() == 1) {
		total_size += compute_size(subdirs[0]);
	}
	else {
		// Launch each subdirectory on a separate thread for parallel processing
		vector<future<uintmax_t>> futures;
		for (const string& sub : subdirs) {
			futures.emplace_back(async(launch::async, compute_size, sub));
		}
		// Collect results from all threads and add to the running total
		for (auto& f : futures) {
			total_size += f.get();
		}
	}
	return total_size;
}

LS_API string format_size(uintmax_t bytes) {
	const char* const units[] = { "B", "KB", "MB", "GB", "TB" };
	int index = 0;
	double size = static_cast<double>(bytes);
	while (size >= 1024.0 && index < 4) {
		size /= 1024.0;
		++index;
	}
	ostringstream oss;
	if (index == 0) {
		oss << bytes << "  B";
	} else {
		oss << fixed << setprecision(2) << size << " " << units[index];
	}
	return oss.str();
}

#ifndef LS_TEST

int main(int argc, char** argv) {
	vector<string> path_args{};
	for (int i = 1; i < argc; ++i) {
		const string arg = argv[i];
		if (arg == "-h" || arg == "--help") {
			print_usage();
			return 0;
		}
		if (arg[0] == '-') {
			cerr << "Error: Unknown option: " << arg << "\n";
			print_usage(cerr);
			return 1;
		}
		path_args.push_back(arg);
	}
	if (path_args.empty()) {
		path_args.push_back(".");
	}

	try {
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

		vector<DirEntry> files{};
		vector<DirEntry> dirs{};
		vector<DirEntry> others{};
		for (const string& dir : path_args) {
			for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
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
		}
		if (files.empty() && dirs.empty() && others.empty()) {
			cout << "Empty" << endl;
			return 0;
		}

	sort(dirs.begin(), dirs.end());
	sort(files.begin(), files.end());
	sort(others.begin(), others.end());

	cout << "\033[94m";
		for (const auto& [size, name] : dirs) {
			cout << right << setw(10) << format_size(size) << "  " << left << name << "\n";
		}
		cout << "\033[0m" << "\033[95m";
		for (const auto& [size, name] : others) {
			cout << right << setw(10) << format_size(size) << "  " << left << name << "\n";
		}
		cout << "\033[0m";
		for (const auto& [size, name] : files) {
			cout << right << setw(10) << format_size(size) << "  " << left << name << "\n";
		}
		cout << "\033[0m";
	}
	catch (const std::exception& e) {
		cerr << "Error: " << e.what() << "\n";
		return 1;
	}
	return 0;
}

#endif // LS_TEST
