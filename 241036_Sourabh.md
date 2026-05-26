# CS253 Assignment 1 — Versioned File Indexer

**Name:** Sourabh | **Roll No:** 241036

## Compile

```bash
g++ -std=c++17 -o analyzer 241036_Sourabh.cpp
```

## Run

### Word Count Query

Returns the frequency of a word in a file.

```bash
./analyzer --file <path> --version <name> --buffer <256-1024> --query word --word <token>
```

| Argument | Description |
|---|---|
| `--file` | Path to input text file |
| `--version` | Version label for the file |
| `--buffer` | Buffer size in KB (256–1024) |
| `--query word` | Selects word count query |
| `--word` | The word to look up |

### Top-K Query

Displays the K most frequent words (descending order).

```bash
./analyzer --file <path> --version <name> --buffer <256-1024> --query top --top <k>
```

| Argument | Description |
|---|---|
| `--file` | Path to input text file |
| `--version` | Version label for the file |
| `--buffer` | Buffer size in KB (256–1024) |
| `--query top` | Selects top-K query |
| `--top` | Number of top results to display |

### Diff Query

Compares word frequency between two file versions.

```bash
./analyzer --file1 <path1> --version1 <name1> \
           --file2 <path2> --version2 <name2> \
           --buffer <256-1024> --query diff --word <token>
```

| Argument | Description |
|---|---|
| `--file1` | Path to first input file |
| `--version1` | Version label for first file |
| `--file2` | Path to second input file |
| `--version2` | Version label for second file |
| `--buffer` | Buffer size in KB (256–1024) |
| `--query diff` | Selects difference query |
| `--word` | The word to compare |
