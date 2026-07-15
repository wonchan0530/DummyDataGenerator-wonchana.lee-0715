# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Purpose

A PoC command-line tool that generates dummy/test data for testing purposes. It reads a JSON config describing field-level generation rules and writes a generated JSON dataset. There is no live DB connection — JSON is the persistence/interchange format.

## Build & Run

```
cmake -S . -B build
cmake --build build
./build/dummy_data_generator config/sample_config.json
```

`nlohmann_json` is fetched automatically via CMake `FetchContent` (requires network access on first configure). Generated output is written wherever the config's `output` field points (default sample writes to `output/data.json`, which is gitignored).

There is no test suite yet (see "Not Yet Decided" below).

## Architecture

- `src/Config.{hpp,cpp}` — parses a config JSON file into a `ddg::Config` (output path, record `count`, optional `seed`, and a list of `FieldSpec`s). Throws `std::runtime_error` on missing/invalid fields.
- `src/Generator.{hpp,cpp}` — `ddg::DataGenerator` holds an `std::mt19937` RNG and turns a `FieldSpec` into a random JSON value, then assembles full records/datasets. Adding a new field type means adding a branch in `DataGenerator::generateField`.
- `src/main.cpp` — CLI entry point: loads the config, seeds the generator (explicit `seed` from config, or `std::random_device` if absent), generates the dataset, creates the output directory if needed, and writes the JSON file.

### Config schema

```json
{
  "output": "output/data.json",
  "count": 20,
  "seed": 42,
  "fields": [
    { "name": "id", "type": "int", "min": 1, "max": 100000 },
    { "name": "username", "type": "string", "length": 8 },
    { "name": "score", "type": "float", "min": 0.0, "max": 100.0 },
    { "name": "active", "type": "bool" }
  ]
}
```

Supported `type` values: `int`, `float`, `bool`, `string` (random alphanumeric of `length`). `seed` is optional; omit it for a nondeterministic run.

## Not Yet Decided

- Testing framework and how to run a single test
- Whether to vendor the JSON library instead of fetching it at configure time (for offline builds)
- Additional field types (e.g. enum/choice, date, nested objects) as real use cases emerge
