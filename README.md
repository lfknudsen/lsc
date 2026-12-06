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
make debug
make test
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

C++17 compliant compiler (e.g. MSVC with Visual Studio 2022).

## See also

[Gaze](https://github.com/lfknudsen/gaze): Lists video files with their resolution, bit-rate, and frame-rate.

[Lsf](https://github.com/lfknudsen/lsf): A similar directory listing tool written in F#.

[Lsr](https://github.com/lfknudsen/lsr): A similar directory listing tool written in Rust.

## LLM Dislaimer
#### How I used it
This was my first attempt at using an LLM for assisting in development.\
In addition to using it for implementation, I continuously prompted it along
the way to evaluate the project structure, specific functions, particular data
structure choices, whether refactoring certain parts would make sense, etc.\
It also wrote the test suite, though I've since found edge
cases it did not take into account, and have added tests for these myself.

#### My impressions
It's pretty 50-50 so far for me on whether its answers are hallucinated when
I use it as a reference tool.\
I can understand why people find it very helpful when working with languages
or frameworks they aren't familiar with. C++ is not a language I've used
all _that_ much at time of writing, for example, and it definitely would
have been a slower process if I had to refresh the language and figure out
how to test the programme, etc., not to mention actually implement all
the functionality.\
For a language like Go, however, which I've used quite a lot recently,
expressing an atomic desire in laconic but natural language rather than just
implementing it does not seem like it would be as helpful. The code is
_already_ a language which expresses my intentions.

#### The big picture
Most of the excitement for this technology seems to come from very weak
programmers, businesses who wish to reduce the number of programmers they
have to pay (by instead becoming dependent on American corporations), and
hustlers trying to exploit this technology to make a quick buck off of others.\
It definitely allows you to get unstuck very fast and can speed up the process
in general, but I worry that people not being forced to problem-solve
is going to lead to problems down the line, and I am unhappy with this
de-democratisation of software development and knowledge,
where we are reliant on enormous foreign companies for the ability to do our
jobs or hobbies.

It is interesting to me that LLMs do not actually give you what you *ask*
for. They give you what they are trained to believe you *want*.

I detest that LLMs operate under the _opposite_ of the principle of least
privilege, where any security concerns are addressed by politely asking it
in an AGENTS.md file from refraining from doing anything untoward.\
That is an enormous vulnerability that is made all the more terrifying by
the prospect of AI agents controlling _other_ agents.

I hope this technology can one day have positive repercussions, but right now
it seems to be the ruin of our industry and craft like so many others.
