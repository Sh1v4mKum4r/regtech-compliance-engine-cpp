# RegTech Compliance Engine (C++)

![Status](https://img.shields.io/badge/Compliance-MiFID_II-blue?style=flat-square)
![Tech](https://img.shields.io/badge/Stack-C++17_|_CMake_|_Docker-green?style=flat-square)
![AI](https://img.shields.io/badge/AI-Gemini_CLI-blue?style=flat-square)
![License](https://img.shields.io/badge/License-MIT-lightgrey?style=flat-square)

> **High-performance C++ implementation of the RegTech Transaction Compliance Engine.**

A single binary (about 2.3 MB) that validates financial transactions against MiFID II/MiFIR rules, generates AI-powered compliance explanations, and produces audit reports. It produces results identical to the Python version, about 5x faster end to end and about 20x faster on startup (see [Performance vs Python](#performance-vs-python)).

---

## Quick Start

```bash
# Build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel $(nproc)

# Run the full pipeline
./build/regtech generate --count 500 --error-rate 0.15
./build/regtech validate
./build/regtech explain
./build/regtech report
```

---

## Architecture

Single binary with subcommands via CLI11:

```
regtech generate   Generate synthetic MiFID II transaction data
regtech validate   Validate transactions against rules.yaml
regtech explain    Add AI/template explanations to validation errors
regtech report     Generate 4-sheet Excel audit report
regtech serve      Start REST API server
```

### Tech Stack

| Component | Library | Purpose |
|-----------|---------|---------|
| Build | CMake 3.20+ / C++17 | Industry standard build system |
| CLI | CLI11 | Subcommand routing |
| JSON | nlohmann/json | Serialization (matches Python output format) |
| YAML | yaml-cpp | Rule configuration loader |
| Excel | libxlsxwriter | Professional audit reports |
| HTTP | cpp-httplib | REST API (3 endpoints) |
| Tests | GoogleTest | Unit + integration tests |

All dependencies fetched automatically via CMake `FetchContent`.

---

## Subcommands

### `regtech generate`

Generate synthetic trade data with configurable error injection.

```bash
regtech generate --count 500 --error-rate 0.15 --output .tmp/transactions.csv --seed 42
```

| Flag | Default | Description |
|------|---------|-------------|
| `--count` | 300 | Number of transactions |
| `--error-rate` | 0.10 | Fraction with intentional errors |
| `--output` | `.tmp/transactions.csv` | Output path |
| `--seed` | 42 | RNG seed for reproducibility |

### `regtech validate`

Apply MiFID II rules to a transaction CSV.

```bash
regtech validate --input .tmp/transactions.csv --rules rules.yaml --output .tmp/validation_results.json
```

Checks: Required fields, format validation, conditional logic, cross-field rules, duplicate detection.

### `regtech explain`

Add regulatory explanations to validation errors.

```bash
# Template mode (deterministic, zero-cost)
regtech explain --input .tmp/validation_results.json --output .tmp/explained.json

# AI mode (Gemini CLI)
regtech explain --ai --input .tmp/validation_results.json --output .tmp/explained.json
```

### `regtech report`

Generate a 4-sheet Excel audit report.

```bash
regtech report --input .tmp/explained.json --output .tmp/report.xlsx
```

Sheets: Compliance Dashboard, Risk Insight, Transaction Details, Error Analysis.

### `regtech serve`

Start a REST API server.

```bash
regtech serve --port 8000
```

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/health` | GET | Health check |
| `/validate` | POST | Upload CSV, get validation results |
| `/download/{id}` | GET | Download Excel report |

---

## Docker

```bash
# Build
docker build -t regtech-cpp .

# Run API server
docker run -p 8000:8000 regtech-cpp

# Run pipeline
docker run regtech-cpp generate --count 500
```

---

## Testing

```bash
# Build with tests
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --parallel $(nproc)

# Run tests
cd build && ctest --output-on-failure
```

Test coverage:
- **Validator**: All check functions, ToTV algorithm, duplicate detection
- **Generator**: ISIN format, error injection types, seed reproducibility
- **Explainer**: Template lookup, fallback behavior
- **Integration**: Full pipeline end-to-end, JSON round-trip

---

## Configuration

Rules are defined in `rules.yaml` (shared with the Python version):

```yaml
- id: XFD-003
  category: cross_field
  severity: Minor
  check: notional_threshold
  threshold: 10000000
  message: "Notional value exceeds 10M LIS threshold"
```

### Rule Categories
1. **Required Fields** (`required_field`): Mandatory data points
2. **Format Checks** (`format`): Length, date, range, set membership
3. **Conditional Logic** (`conditional`): "If Derivative, then Underlying ISIN required"
4. **Cross-Field** (`cross_field`): Date ordering, notional thresholds
5. **Integrity** (`integrity`): Duplicate detection (V46)

---

## Performance vs Python

Measured with `bench/bench.sh` on an Intel i5-10300H laptop (Arch Linux, Release build, `-O3`), on 100,000 synthetic
transactions with a 15% error rate. Both validators reported identical results (15,527 errors with the same severity breakdown).
Times are medians of 5 runs; repeated sessions agreed within about 10%.

| Metric | Python | C++ | Speed-up |
|--------|--------|-----|----------|
| End to end, 100k rows (read CSV, validate, write JSON) | 3.8 s | 0.72 s | about 5.3x |
| Validation logic only (each tool's own timer) | 1.1-1.2 s | 0.19-0.20 s | about 6x |
| Startup plus 10 rows | 86 ms | 4 ms | about 21-23x |

### How it got there (profile first, then fix)

The first C++ version was only about 2x faster end to end. `REGTECH_TIMING=1 regtech validate ...` prints a per-phase
breakdown, which showed where the time went:

| Phase (100k rows) | Before | After | Change |
|-------------------|--------|-------|--------|
| Write JSON | 1.1-2.0 s | 0.22 s | Stream the 69 MB output into one buffer instead of building a nlohmann DOM and pretty-printing it. Output is byte-identical. |
| Validate | 0.39 s | 0.20 s | `get_field` returns a reference, checks trim `string_view`s, rule handlers are resolved once per run instead of once per row, date parsing avoids `substr`/`stoi`, and transactions are moved into results instead of copied. |
| Read CSV | 0.20 s | 0.22 s | Fields are moved instead of copied and maps are pre-sized (roughly unchanged; it is now the next target). |

Every change was checked against the previous build's output byte for byte, and all 41 tests still pass.

Reproduce it:

```bash
git clone https://github.com/Sh1v4mKum4r/regtech-compliance-engine ../regtech-compliance-engine
bench/bench.sh ../regtech-compliance-engine
```

---

## License

MIT License - Educational Prototype for FinTech Portfolios.
