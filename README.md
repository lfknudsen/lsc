# LSC

A directory listing tool that computes and displays the size of files and subdirectories,
categorised by type and colour-coded for quick scanning.

## Compile

```
make
```

Or, build directly with MSBuild:

```
msbuild lsc.vcxproj /p:Configuration=Release /p:Platform=x64
```

Or, open `lsc.sln` in Visual Studio 2022 and build the solution.

## Tests

```
make test
```

Or, compile and run the tests directly:

```
msbuild test\lsc_tests.vcxproj /p:Configuration=Debug /p:Platform=x64
.\tests.exe
```

## Usage

```
lsc [OPTIONS] [DIRECTORY...]

Options:
  -h, --help            Show this help message and exit
  -f, --files           List only regular files
  -d, --dirs            List only directories
  -A, --sort-name-desc  Sort by name descending (reverse alpha)
  -s, --sort-size       Sort by size ascending (smallest first)
  -S, --sort-size-desc  Sort by size descending (largest first)
  -t, --sort-time       Sort by time ascending (oldest first)
  -T, --sort-time-desc  Sort by time descending (newest first)

Arguments:
  DIRECTORY     One or more directories to list (default: current directory)
```

## Dependencies

C++17 compliant compiler (MSVC with Visual Studio 2022).

## See also

[Gaze](https://github.com/lfknudsen/gaze): Lists video files with their resolution, bit-rate, and frame-rate.

[Lsf](https://github.com/lfknudsen/lsf): A similar directory listing tool written in F#.

[LS Plus](https://github.com/lfknudsen/ls_plus): Another minimal `ls` alternative written in C.
