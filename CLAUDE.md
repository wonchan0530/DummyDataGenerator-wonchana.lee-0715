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

Verified working on Windows with MSVC (Visual Studio 18 Community) + Ninja: `cmake -S . -B build -G Ninja` from a VS Developer Command Prompt, then `cmake --build build`.

Run `./build/dummy_data_generator --help` (or `-h`) for usage. Exit codes: `0` success, `1` bad CLI usage (wrong arg count/unknown flag), `2` config load/validation or generation/write/verify failure.

## Test

Tests use CTest with hand-rolled assert macros (`tests/TestUtil.hpp`) — no external test framework, so no extra `FetchContent` dependency beyond `nlohmann_json`.

```
cmake --build build
ctest --test-dir build
ctest --test-dir build -R config      # run a single test group by name
```

- `tests/test_config.cpp` — `Config::loadFromFile` valid-parse and each validation-failure case.
- `tests/test_generator.cpp` — seeded reproducibility and per-type value-range checks.
- `tests/test_e2e.cpp` — runs the built `dummy_data_generator` binary end-to-end (via `$<TARGET_FILE:dummy_data_generator>`) against a temp config and checks exit codes and output JSON. On Windows this spawns the binary via `std::system`/`cmd.exe`, which requires an extra outer quote layer around multi-argument commands (see `runCommand` in that file) — a real quirk found only by actually running the test on Windows.

All 3 tests pass (`ctest --test-dir build`) as of the last verified build.

## Architecture

- `src/Config.{hpp,cpp}` — parses a config JSON file into a `ddg::Config` (output path, record `count`, optional `seed`, and a list of `FieldSpec`s). `FieldSpec::type` is a `ddg::FieldType` enum, parsed once from the JSON type name via `parseFieldType` (`kFieldTypesByName` in `Config.hpp` is the single source of truth for type names). Validates as much as possible at load time (required keys, `count >= 0`, `type` recognized, `min <= max`, `length >= 0`, enum `values` non-empty, date range validity — including caching the parsed `minDateDays`/`maxDateDays` so Generator doesn't reparse them per record) and throws `std::runtime_error` with the offending field index/name on failure.
- `src/Generator.{hpp,cpp}` — `ddg::DataGenerator` holds an `std::mt19937` RNG and turns a `FieldSpec` into a random JSON value via an exhaustive `switch` over `FieldType`, then assembles full records/datasets. Adding a new field type means adding one entry to `kFieldTypesByName` (`Config.hpp`), one validation branch in `Config::parseField`, and one `case` in `DataGenerator::generateField` — the compiler flags a missing `case` since the switch has no `default`.
- `src/DateUtil.{hpp,cpp}` — civil-date <-> day-count conversion (Howard Hinnant's algorithm) used by both `Config` (validating `date` field ranges) and `Generator` (sampling a date within range), so date logic isn't duplicated.
- `src/main.cpp` — CLI entry point: loads the config, seeds the generator (explicit `seed` from config, or `std::random_device` if absent), generates the dataset, creates the output directory if needed, writes the JSON file, then re-reads it via `ddg::verifyDataset` (record count and per-record field presence) before reporting success.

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
    { "name": "active", "type": "bool" },
    { "name": "role", "type": "enum", "values": ["admin", "user", "guest"] },
    { "name": "signupDate", "type": "date", "minDate": "2023-01-01", "maxDate": "2026-07-15" },
    { "name": "address", "type": "object", "fields": [
      { "name": "street", "type": "string", "length": 12 },
      { "name": "city", "type": "enum", "values": ["Seoul", "Busan", "Incheon"] }
    ] }
  ]
}
```

Supported `type` values: `int`, `float`, `bool`, `string` (random alphanumeric of `length`), `enum` (random pick from `values`), `date` (random ISO date between `minDate`/`maxDate`, inclusive), `object` (nested record generated recursively from its own `fields` array). `seed` is optional; omit it for a nondeterministic run.

## Not Yet Decided

- Whether to vendor the JSON library instead of fetching it at configure time (for offline builds)
- Performance at large `count` (tens of thousands+ records) has not been measured

Cross-schema relationships are explicitly out of scope — see PRD.md section 6, not a TBD.
