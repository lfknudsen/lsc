# LSC

Directory listing which computes and displays the size of files and subdirectories,
categorized by type and colour-coded for quick scanning.

## Compile

```
cl /std:c++17 /EHsc ls.cpp /Fe:lsc.exe
```

Or, open `lsc.sln` in Visual Studio 2022 and build the solution.

The compiled binary is placed in `x64\Debug\lsc.exe`.

## Tests

```
cl /std:c++17 /EHsc /I test test/tests.cpp /Fe:test/tests.exe
.\test\tests.exe
```

## Usage

```
lsc [OPTIONS] [DIRECTORY]
```

| Argument    | Description                                      |
|-------------|--------------------------------------------------|
| `DIRECTORY` | Directory to list (default: current directory)   |
| `-h`        | Show help message and exit                       |
| `--help`    | Show help message and exit                       |

## Dependencies

C++17 compliant compiler (MSVC with Visual Studio 2022).

## See also

[Lsf](https://github.com/lfknudsen/lsf): A similar directory listing tool written in F#.

[LS Plus](https://github.com/lfknudsen/ls_plus): Another minimal `ls` alternative written in C.