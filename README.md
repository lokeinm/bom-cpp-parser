# bom-cpp-parser

A command-line **bill-of-materials (BOM) roll-up tool** in modern C++17, built to
practice core C/C++ skills: manual CSV parsing, a small tree algorithm, RAII/STL
containers, exceptions for error handling, CMake, and unit testing with GoogleTest.

## What it does

Given a flat CSV of parts where each row optionally names a parent part, it:

1. **Flags orphaned components** — rows whose `parent_id` doesn't match any known
   part (a common data-entry error in real BOMs).
2. **Detects structural cycles** — e.g. part A's parent is B, and B's parent is A.
   This can't be resolved to a real quantity, so it's reported as an error rather
   than silently dropped.
3. **Rolls up total quantities** — multiplies `quantity` down the assembly tree.
   Example: 2 gearboxes × 1 housing per gearbox × 4 bolts per housing = 8 bolts
   total.

## CSV format

```
part_id,parent_id,description,quantity
ASM-100,,Gearbox Assembly,2
MFG-201,ASM-100,Housing,1
PUR-301,MFG-201,M6 Bolt,4
```

`parent_id` is empty for a top-level assembly. `quantity` is how many of that
part are needed per one unit of its parent (or, for a top-level assembly, how
many you're building).

## Build & test

Prerequisites: CMake 3.16+, a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

GoogleTest is fetched automatically by CMake (`FetchContent`) — nothing to
install by hand.

## Run it

```bash
./build/bom_cli data/sample_bom.csv
```

```
PART ID       DESCRIPTION                       TOTAL QTY
------------------------------------------------------------
PUR-301       M6 Bolt                           8
MFG-201       Housing                           2
ASM-100       Gearbox Assembly                  2
...
```

Try `data/sample_bom_with_orphan.csv` to see the missing-component warning.

## Project layout

```
include/bom/   public headers (Part, BomParser, BomTree)
src/           implementations
apps/          the bom_cli executable
tests/         GoogleTest unit tests (14 cases: parser + tree logic)
data/          sample CSVs
```

## Design notes

- `BomParser` does hand-rolled CSV parsing (no library) and throws `ParseError`
  with a line number on malformed input — deliberately strict, since a BOM
  feeding a manufacturing process shouldn't silently accept bad data.
- `BomTree` builds an in-memory tree from the flat part list and rolls up
  quantities with a depth-first traversal seeded from top-level assemblies.
  A part that isn't reachable from any root — because its parent chain loops
  back on itself — can never resolve to a real quantity, so `rollup()` detects
  that case and throws `CycleError` instead of returning wrong numbers.

## What I'd add next

- Support quoted/escaped CSV fields (current parser assumes plain, comma-free text).
- A `--json` output mode for piping into other tools.
- Multiple top-level assemblies sharing common sub-components, with a combined
  "total raw material" report.
