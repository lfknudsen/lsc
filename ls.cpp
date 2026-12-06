#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <future>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <stdio.h>
#ifdef _WIN32
	#include <io.h>
	#include <windows.h>
#else
	#include <unistd.h>
#endif

using namespace std;
namespace fs = std::filesystem;

// Expose functions for testing when LS_TEST is defined; otherwise keep them static
#ifdef LS_TEST
	#define LS_API
#else
	#define LS_API static
#endif

// Directory entry with size, name, and modification time; sorted alphabetically by name
struct DirEntry {
	uintmax_t size;
	string name;
	string normalised_name;
	string last_modified;
	bool operator<(const DirEntry& other) const { return normalised_name < other.normalised_name; }
};

// Format a filesystem time point as "YYYY-MM-DD HH:MM"
LS_API string format_time(fs::file_time_type wtime) {
	// Convert file_time_type to system_clock using the clock offset trick
	// (file_time_type uses a different clock on MSVC; C++20 adds file_clock::to_sys)
	auto sys_tp = chrono::time_point_cast<chrono::system_clock::duration>(
		wtime - fs::file_time_type::clock::now() + chrono::system_clock::now());
	auto timet = chrono::system_clock::to_time_t(sys_tp);
	struct tm tm_buf;
#ifdef _WIN32
	localtime_s(&tm_buf, &timet);
#else
	localtime_r(&timet, &tm_buf);
#endif
	ostringstream oss;
	oss << setfill('0') << setw(4) << (1900 + tm_buf.tm_year) << '-'
	    << setw(2) << (1 + tm_buf.tm_mon) << '-'
	    << setw(2) << tm_buf.tm_mday << ' '
	    << setw(2) << tm_buf.tm_hour << ':'
	    << setw(2) << tm_buf.tm_min;
	return oss.str();
}

// Print command-line usage help to the specified output stream
LS_API void print_usage(ostream& out = cout) {
	out << "Usage: lsc [OPTIONS] [DIRECTORY...]\n"
		<< "\n"
		<< "List directory contents with sizes of files and subdirectories.\n"
		<< "\n"
		<< "Options:\n"
 		<< "  -h, --help            Show this help message and exit\n"
 		<< "  -f, --files           List only regular files\n"
 		<< "  -d, --dirs            List only directories\n"
		<< "  -s, --sort-size       Sort by size ascending (smallest first)\n"
		<< "  -S, --sort-size-desc  Sort by size descending (largest first)\n"
  		<< "  -A, --sort-name-desc  Sort by name descending (reverse alpha)\n"
		<< "  -t, --sort-time       Sort by time ascending (oldest first)\n"
		<< "  -T, --sort-time-desc  Sort by time descending (newest first)\n"
		<< "\n"
		<< "Arguments:\n"
		<< "  DIRECTORY     Directories to list (default: current directory)\n";
}

LS_API uintmax_t compute_size(const fs::path& dir) {
	uintmax_t total_size = 0ull;
	vector<fs::path> subdirs;
	// First pass: sum file sizes and collect subdirectory paths
	for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
		if (entry.is_symlink()) {
			continue;
		}
		if (entry.is_directory()) {
			subdirs.emplace_back(entry.path());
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
		for (const fs::path& sub : subdirs) {
			futures.emplace_back(async(launch::async, compute_size, sub));
		}
		// Collect results from all threads and add to the running total
		for (auto& f : futures) {
			total_size += f.get();
		}
	}
	return total_size;
}

// Apply a comparator to all three category vectors
static void sort_all(vector<DirEntry>& dirs, vector<DirEntry>& files,
                     vector<DirEntry>& others,
                     const function<bool(const DirEntry&, const DirEntry&)>& cmp) {
	sort(dirs.begin(), dirs.end(), cmp);
	sort(files.begin(), files.end(), cmp);
	sort(others.begin(), others.end(), cmp);
}

// Format byte count as a human-readable string (e.g. "1.50 MB"), capped at TB
LS_API string format_size(uintmax_t bytes) {
#ifdef _WIN32
	constexpr double bytes_per_kb = 1024.0;
#else
	constexpr double bytes_per_kb = 1000.0;
#endif
	const char* const units[] = { "B", "KB", "MB", "GB", "TB" };
	int index = 0;
	double size = static_cast<double>(bytes);
	// Scale up to the appropriate unit, stopping at TB
	while (size >= bytes_per_kb && index < 4) {
		size /= bytes_per_kb;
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

// Flags set by process_short_option
static bool files_only = false;
static bool dirs_only = false;
static bool sort_by_size_desc = false;
static bool sort_by_size_asc = false;
static bool sort_by_name_desc = false;
static bool sort_by_time_desc = false;
static bool sort_by_time_asc = false;

// Process a single short option character
static void process_short_option(char opt, ostream& err = cerr) {
	switch (opt) {
		case 'h':
			print_usage();
			exit(0);
		case 'f':
			files_only = true;
			break;
		case 'd':
			dirs_only = true;
			break;
		case 'S':
			sort_by_size_desc = true;
			break;
		case 's':
			sort_by_size_asc = true;
			break;
		case 'A':
			sort_by_name_desc = true;
			break;
		case 'T':
			sort_by_time_desc = true;
			break;
		case 't':
			sort_by_time_asc = true;
			break;
		default:
			err << "Error: Unknown option: -" << opt << "\n";
			print_usage(err);
			exit(1);
	}
}

int main(int argc, char** argv) {
	// Parse command-line arguments: POSIX-compliant short option bundling
	vector<string> path_args{};
	bool end_of_options = false;
	for (int i = 1; i < argc; ++i) {
		const string arg = argv[i];
		// End of options: treat all remaining args as paths
		if (!end_of_options && arg == "--") {
			end_of_options = true;
			continue;
		}
		// After --, everything is a path argument
		if (end_of_options) {
			path_args.push_back(arg);
			continue;
		}
		// Long options
		if (arg == "--help") {
			print_usage();
			return 0;
		}
		if (arg == "--files") {
			files_only = true;
			continue;
		}
		if (arg == "--dirs") {
			dirs_only = true;
			continue;
		}
		if (arg == "--sort-size-desc") {
			sort_by_size_desc = true;
			continue;
		}
		if (arg == "--sort-size") {
			sort_by_size_asc = true;
			continue;
		}
		if (arg == "--sort-name-desc") {
			sort_by_name_desc = true;
			continue;
		}
		if (arg == "--sort-time-desc") {
			sort_by_time_desc = true;
			continue;
		}
		if (arg == "--sort-time") {
			sort_by_time_asc = true;
			continue;
		}
		// Short options: support POSIX bundling (e.g. -sf = -s -f)
		if (arg[0] == '-' && arg[1] != '\0' && arg[1] != '-') {
			for (size_t j = 1; j < arg.size(); ++j) {
				process_short_option(arg[j]);
			}
			continue;
		}
		// Reject bare '-' as an option
		if (arg == "-") {
			cerr << "Error: Unknown option: -\n";
			print_usage(cerr);
			return 1;
		}
		path_args.push_back(arg);
	}
	if (path_args.empty()) {
		path_args.push_back(".");
	}

	try {
		// Set up Windows console for UTF-8 output and ANSI colour codes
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

		// Categorise directory entries into files, directories, and others
		vector<DirEntry> files{};
		vector<DirEntry> dirs{};
		vector<DirEntry> others{};
		for (const string& dir : path_args) {
			const fs::path p = fs::path(dir);
			for (const fs::directory_entry& entry : fs::directory_iterator(p)) {
				const string name = entry.path().filename().u8string();
				const string mtime = format_time(entry.last_write_time());
				if (entry.is_regular_file()) {
					files.push_back({entry.file_size(), name, name, mtime});
				}
				else if (entry.is_directory()) {
					dirs.push_back({compute_size(entry.path().u8string()), name, name, mtime});
				}
				else {
					others.push_back({entry.file_size(), name, name, mtime});
				}
			}
		}
		if (files.empty() && dirs.empty() && others.empty()) {
			cout << "Empty" << endl;
			return 0;
		}

 		// Sort each category using the selected comparator
 		if (sort_by_size_desc)
 			sort_all(dirs, files, others, [](const DirEntry& a, const DirEntry& b) {
 				return a.size > b.size;
 			});
 		else if (sort_by_size_asc)
 			sort_all(dirs, files, others, [](const DirEntry& a, const DirEntry& b) {
 				return a.size < b.size;
 			});
 		else if (sort_by_name_desc)
 			sort_all(dirs, files, others, [](const DirEntry& a, const DirEntry& b) {
 				return a.normalised_name > b.normalised_name;
 			});
 		else if (sort_by_time_desc)
 			sort_all(dirs, files, others, [](const DirEntry& a, const DirEntry& b) {
 				return a.last_modified > b.last_modified;
 			});
 		else if (sort_by_time_asc)
 			sort_all(dirs, files, others, [](const DirEntry& a, const DirEntry& b) {
 				return a.last_modified < b.last_modified;
 			});
 		else
 			sort_all(dirs, files, others, [](const DirEntry& a, const DirEntry& b) {
 				return a.name < b.name;
 			});

#ifdef _WIN32
		const bool shouldPrintColour = _isatty(_fileno(stdout));
#else
		const bool shouldPrintColour = isatty(fileno(stdout));
#endif
		const char* bold = shouldPrintColour ? "\033[1m" : "";
		const char* blue = shouldPrintColour ? "\033[94m" : "";
		const char* magenta = shouldPrintColour ? "\033[95m" : "";

		if (shouldPrintColour) {
		// Print header with a separator line to distinguish it from the entries
		cout << bold << right << setw(10) << "Size" << "\033[0m" << "  "
		     << bold << left << setw(16) << "Modified" << "\033[0m" << "  "
		     << bold << left << "Name" << "\033[0m" << "\n"
		     << "----------  " << string(16, '-') << "  " << string(10, '-') << "\n";
		}

		// Print directories in blue, others in magenta, files in default colour
		if (!files_only) {
			for (const auto& [size, name, _, mtime] : dirs) {
				cout << right << setw(10) << format_size(size) << "  "
				     << left << setw(16) << mtime << "  " << blue
				     << name << "\033[0m" << "\n";
			}
		}
		if (!dirs_only) {
			for (const auto& [size, name, _, mtime] : files) {
				cout << right << setw(10) << format_size(size) << "  "
				     << left << setw(16) << mtime << "  "
				     << name << "\n";
			}
		}
		if (!files_only && !dirs_only) {
			for (const auto& [size, name, _, mtime] : others) {
				cout << right << setw(10) << format_size(size) << "  "
				     << left << setw(16) << mtime << "  " << magenta
				     << name << "\033[0m" << "\n";
			}
		}
	}
	catch (const std::exception& e) {
		cerr << "Error: " << e.what() << "\n";
		return 1;
	}
	return 0;
}

#endif // LS_TEST
