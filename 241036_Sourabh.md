# CS253 Assignment 1 — Memory-Efficient Versioned File Indexer

**Name:** Sourabh | **Roll No:** 241036

## Overview

This program implements a memory-efficient versioned file indexer in C++.
It processes large text files incrementally using a fixed-size buffer and builds a word-level frequency index for one or more versions.
The implementation supports case-insensitive word matching and handles tokens split across buffer boundaries.

## Compile

```bash
g++ -std=c++17 -o analyzer 241036_Sourabh.cpp
```

## Usage

The program accepts command-line arguments and supports three query types: `word`, `top`, and `diff`.
The buffer size must be specified in kilobytes and must be between `256` and `1024`.

### Word Count Query

Returns the frequency of a word in a specified version.

```bash
./analyzer --file <path> --version <name> --buffer <256-1024> --query word --word <token>
```

| Argument | Description |
|---|---|
| `--file` | Path to input text file |
| `--version` | Version identifier for the file |
| `--buffer` | Fixed buffer size in KB (256–1024) |
| `--query word` | Selects word count query |
| `--word` | Word token to look up |

### Top-K Query

Displays the top-K most frequent words in a specified version.
The output is sorted by descending frequency, with ties broken alphabetically.

```bash
./analyzer --file <path> --version <name> --buffer <256-1024> --query top --top <k>
```

| Argument | Description |
|---|---|
| `--file` | Path to input text file |
| `--version` | Version identifier for the file |
| `--buffer` | Fixed buffer size in KB (256–1024) |
| `--query top` | Selects top-K query |
| `--top` | Number of top results to display |

### Diff Query

Compares the frequency difference of a word between two versions.

```bash
./analyzer --file1 <path1> --version1 <name1> \
           --file2 <path2> --version2 <name2> \
           --buffer <256-1024> --query diff --word <token>
```

| Argument | Description |
|---|---|
| `--file1` | Path to first input file |
| `--version1` | Version identifier for first file |
| `--file2` | Path to second input file |
| `--version2` | Version identifier for second file |
| `--buffer` | Fixed buffer size in KB (256–1024) |
| `--query diff` | Selects difference query |
| `--word` | Word token to compare |

## Design and Implementation

The implementation uses the following user-defined classes:

- `BufferedFileReader`: reads the input file in fixed-size chunks and prevents the entire file from being loaded into memory.
- `Tokenizer`: abstract base class for token extraction.
- `LineTokenizer` and `AlphanumTokenizer`: derived tokenizers that implement runtime polymorphism.
- `VersionedIndex`: manages separate word-frequency maps for each version.
- `QueryProcessor`: executes `word`, `top`, and `diff` queries using the versioned index.

Additional C++ features used:

- Template class `KeyValueStore<T>` for storing versioned frequency data.
- Overloaded `KeyValueStore::increment` methods for frequency updates.
- Exception handling via `try`, `catch`, and `throw` for invalid input and file errors.
- Runtime polymorphism through virtual functions in the tokenizer hierarchy.

## Notes

- Words are defined as contiguous alphanumeric sequences and matched case-insensitively.
- Buffer sizes must be between `256` and `1024` KB inclusive.
- The program prints version information, query results, buffer size, and total execution time.
- The dataset files should not be modified.
