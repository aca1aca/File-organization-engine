<div align="center">

# 🗄️ Electronics Store — File Organization Engine in C

**Sequential and index-sequential file organization, built from scratch in pure C**

[![CI](https://github.com/aca1aca/File-organization-engine/actions/workflows/ci.yml/badge.svg)](https://github.com/aca1aca/File-organization-engine/actions/workflows/ci.yml)
[![Language](https://img.shields.io/badge/language-C11-00599C?style=for-the-badge&logo=c&logoColor=white)](https://en.wikipedia.org/wiki/C11_(C_standard_revision))
[![Build](https://img.shields.io/badge/build-Make-427819?style=for-the-badge&logo=gnu&logoColor=white)](#-build--run)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-informational?style=for-the-badge&logo=linux&logoColor=white)](#-build--run)
[![Dependencies](https://img.shields.io/badge/dependencies-none-success?style=for-the-badge)](#-build--run)
[![Course](https://img.shields.io/badge/course-Databases%201-8A2BE2?style=for-the-badge)](#-about)

<br/>

![Lines of code](https://img.shields.io/badge/lines%20of%20code-~2.6k-blue)
![Modules](https://img.shields.io/badge/modules-14-informational)
![Tests](https://img.shields.io/badge/end--to--end%20tests-43%20passing-brightgreen)
![Sanitizers](https://img.shields.io/badge/ASan%20%2B%20UBSan-clean-brightgreen)
![Warnings](https://img.shields.io/badge/-Wall%20--Wextra%20--Wpedantic-0%20warnings-brightgreen)

</div>

---

## 📖 About

This project is a **low-level storage engine** for an electronics store, written in plain C with no external libraries. It does not use a database system. Instead, it implements the core mechanisms behind one by hand: **blocked binary files, primary keys, a tree index, sorted overflow chains, logical deletion, change propagation between files and an operation log**.

It started as the semester project for the **Databases 1** university course (*Project #88 — Electronics Store*). It was later refactored into a modular codebase with a Makefile, an automated end-to-end test suite and CI.

The program reads raw device and purchase data, aggregates it, and stores the result in two file organizations that are kept in sync:

| Part | Organization | Purpose |
|------|--------------|---------|
| **Part 1** | Sequential file, blocking factor `f = 4` | Aggregated, key-sorted data for batch processing and reports |
| **Part 2** | Index-sequential file: index zone + primary zone + overflow zone | Keyed access, ordered inserts, updates and logical deletes |

Every insert, update or delete made through Part 2 is **propagated back to the sequential file**. Purchase shares are **recalculated in both files**, and each change is recorded in a blocked **binary log**.

---

## ✨ Features

### Part 1 — Sequential file
- 📥 **Text input parsing** of `devices.txt` and `purchases.txt`, with validation of IDs, stock flags and duplicate keys
- 🧮 **Aggregation**: purchases are joined to devices on `device_id`, which gives each device its units sold, total revenue (`Σ quantity × price`) and share of all units sold (0–1)
- 🔢 **Key ordering** with `qsort`
- 📦 **Blocked binary storage**: 4 records per block, written block by block
- 📊 **Reports**:
  - in-stock devices whose **revenue per unit** is above the global average
  - per-type report written to an **unblocked** binary file (`f = 1`)

### Part 2 — Index-sequential file
- 🏷️ **Named file sets**: `<name>_index.bin`, `<name>_primary.bin`, `<name>_overflow.bin`
- 🌳 **Index zone**: a tree node of order `n = 2` holding `(min key, block address)` for both primary blocks. The first key is `INT_MIN`, so every key maps to a block
- 🧱 **Primary zone**: 2 blocks of 4 records. Each block stores the head of its own overflow chain
- 🔗 **Overflow zone**: one record per block, linked into **chains kept sorted by key**. A record is never moved once written, only the links change
- ➕ **Ordered insert**:
  - shifts records inside the block to make room
  - pushes the displaced record into the block's sorted overflow chain
  - updates the index when a block gets a new minimum key
  - rejects duplicate keys, and reuses a logically deleted record with the same key
- ✏️ **Update** of any field, in either zone
- 🗑️ **Logical delete** with a status byte (`A` = active, `D` = deleted)
- 📈 **Ordered processing by type**: walks every primary block followed by its overflow chain, so records are read in key order

### Consistency & logging
- 🔄 **Propagation from Part 2 to Part 1** of inserts (sorted rewrite), updates (in place) and logical deletes
- ♻️ **Two-pass recalculation** of the derived `purchase_share` field in both files after every change
- 📝 **Binary log** (`log.bin`) with `f = 6`. Entries are addressed directly by ID, and numbering continues across program runs
- 📋 Log report with insert and update counts for each device

### Engineering
- 🧩 **14 modules** with clear responsibilities and documented headers
- 🛡️ **Validated input**: bad numbers, unknown options and empty values are asked for again, and end-of-file exits cleanly
- 🔒 **Safe string handling**: bounded copies and length-limited `fscanf` everywhere
- ✅ **43 end-to-end tests**, also run under **AddressSanitizer + UndefinedBehaviorSanitizer**
- 🤖 **GitHub Actions CI**: GCC and Clang on Linux with `-Werror`, plus a MinGW build on Windows

---

## 🧩 Code architecture

```mermaid
flowchart TD
    MAIN["main.c"] --> MENU["menu.c<br/><i>console UI</i>"]

    MENU --> SEQ["sequential_file.c<br/><i>Part 1: build · read · write · display</i>"]
    MENU --> REP["reports.c<br/><i>above average · by type · ordered processing</i>"]
    MENU --> IS["index_sequential.c<br/><i>Part 2: build · search · ordered insert · display</i>"]
    MENU --> OPS["operations.c<br/><i>insert · modify · delete pipelines</i>"]
    MENU --> LOG["log.c<br/><i>blocked log f = 6</i>"]

    OPS --> IS
    OPS --> SYNC["sync.c<br/><i>propagation · share recalculation</i>"]
    OPS --> LOG
    IS --> OVF["overflow_zone.c<br/><i>sorted chains</i>"]
    IS --> SEQ
    SYNC --> SEQ
    REP --> SEQ

    subgraph CORE["Core"]
        MODELS["models.h / models.c<br/><i>on-disk layouts</i>"]
        STATE["app_state.c<br/><i>active files</i>"]
        CONFIG["config.h<br/><i>blocking factors · limits</i>"]
    end

    subgraph UTIL["Utilities"]
        FILEU["file_utils.c<br/><i>random-access record I/O</i>"]
        INPUT["input.c<br/><i>validated console input</i>"]
        STR["str_utils.c<br/><i>safe strings · parsing</i>"]
    end

    IS -.-> CORE
    SEQ -.-> CORE
    SYNC -.-> UTIL
    IS -.-> UTIL
```

### Project structure

```text
.
├── include/                 # public headers, one per module
│   ├── config.h             # blocking factors, field sizes, file names
│   ├── models.h             # every on-disk record and block layout
│   └── ...
├── src/
│   ├── main.c               # entry point
│   ├── menu.c               # console UI
│   ├── sequential_file.c    # Part 1 - blocked sequential file
│   ├── index_sequential.c   # Part 2 - index / primary / overflow zones
│   ├── overflow_zone.c      # sorted overflow chains
│   ├── operations.c         # insert / modify / delete pipelines
│   ├── sync.c               # Part 2 -> Part 1 propagation, share recalculation
│   ├── reports.c            # analytical reports
│   ├── log.c                # blocked operation log
│   ├── models.c             # conversions between the two organizations
│   ├── app_state.c          # active files
│   ├── file_utils.c         # fseek/fread/fwrite helpers
│   ├── input.c              # validated console input
│   └── str_utils.c          # safe strings and number parsing
├── data/                    # sample input (13 devices, 20 purchases)
├── docs/diagrams/           # every diagram of this README as JPG
├── scripts/
│   └── render_diagrams.sh   # regenerates docs/diagrams from this README
├── tests/
│   ├── run_tests.sh         # end-to-end test suite
│   └── fixtures/            # extra datasets for edge cases
├── .github/workflows/ci.yml
└── Makefile
```

---

## 🏗️ Data flow

```mermaid
flowchart LR
    subgraph INPUT["📄 Text input"]
        U["devices.txt"]
        K["purchases.txt"]
    end

    subgraph P1["Part 1 — Sequential"]
        AGG["Aggregation<br/>join · units · revenue · share"]
        SORT["qsort by key"]
        SEQ[("aggregated.bin<br/>blocked f=4")]
        REP[("type_report.bin<br/>unblocked f=1")]
    end

    subgraph P2["Part 2 — Index-sequential"]
        IDX[("store_index.bin<br/>index zone")]
        PRIM[("store_primary.bin<br/>primary zone")]
        OVF[("store_overflow.bin<br/>overflow zone")]
    end

    LOG[("log.bin<br/>blocked f=6")]

    U --> AGG
    K --> AGG
    AGG --> SORT --> SEQ
    SEQ -->|"type report"| REP
    SEQ ==>|"build: records 1–8"| PRIM
    SEQ ==>|"build: records 9+"| OVF
    IDX -->|"block address"| PRIM
    PRIM <-->|"sorted overflow chains"| OVF
    P2 -. "propagate insert / update / delete" .-> SEQ
    P2 -. "INSERT / UPDATE" .-> LOG
```

### Program menu

```mermaid
flowchart LR
    M(["Main menu<br/>shows active files + propagation status"]) --> D1["1 · Sequential file (Part 1)"]
    M --> D2["2 · Index-sequential file (Part 2)"]
    M --> X["0 · Exit"]

    D1 --> A1["1 · Select active file"]
    D1 --> A2["2 · Build binary file from text input"]
    D1 --> A3["3 · In-stock devices above average"]
    D1 --> A4["4 · Report by device type"]
    D1 --> A5["5 · Show file contents"]

    D2 --> B1["1 · Select active file"]
    D2 --> B2["2 · Build index-sequential file"]
    D2 --> B3["3 · Insert record ➜ Part 1"]
    D2 --> B4["4 · Modify record ➜ Part 1"]
    D2 --> B5["5 · Logical delete ➜ Part 1"]
    D2 --> B6["6 · Ordered processing by type"]
    D2 --> B7["7 · Show file contents"]
    D2 --> B8["8 · Log report"]
```

---

## 🧬 Data model

```mermaid
erDiagram
    Device ||--o{ Purchase : "is bought in"
    Device ||--|| AggregatedRecord : "aggregated into"
    AggregatedRecord }o--|| SeqBlock : "stored in (x4)"
    AggregatedRecord ||--|| IsRecord : "loaded into"
    IsRecord }o--|| PrimaryBlock : "stored in (x4)"
    PrimaryBlock ||--o{ OverflowBlock : "sorted overflow chain"
    IndexNode ||--|{ PrimaryBlock : "addresses"
    LogEntry }o--|| IsRecord : "records change of"

    Device {
        int id PK
        char name "30"
        char brand "20"
        char type "15"
        int weight
        char country "15"
        float price
        char in_stock "YES or NO"
    }
    Purchase {
        int id PK
        int device_id FK
        char datetime "DD-MM-YYYY_HH:mm"
        char customer "25"
        int quantity
    }
    AggregatedRecord {
        int device_id PK
        char name
        char brand
        char type
        char in_stock
        float purchase_share "0-1"
        float total_revenue
        int units_sold
        int is_deleted
    }
    SeqBlock {
        AggregatedRecord records "x4"
    }
    IsRecord {
        int device_id PK
        float purchase_share
        float total_revenue
        int units_sold
        char status "A or D"
        int next_overflow "next in chain"
    }
    PrimaryBlock {
        IsRecord records "x4"
        int overflow_head "chain head"
    }
    OverflowBlock {
        IsRecord record "x1"
    }
    IndexNode {
        int key0 "INT_MIN"
        int address0 "block 0"
        int key1 "min key of block 1"
        int address1 "block 1"
        int left_child
        int right_child
    }
    LogEntry {
        int id PK
        int device_id FK
        char operation "INSERT or UPDATE"
    }
```

---

## 💾 On-disk layout

### Part 1 — Sequential file (`f = 4`)

13 records sorted by key → ⌈13 / 4⌉ = **4 blocks**. Empty slots have key `0` and are shown as `*`. A logically deleted record stays in place with `is_deleted = 1`.

```mermaid
block-beta
    columns 5
    b0["Block 0"] r1["1"] r2["2"] r3["3"] r4["4"]
    b1["Block 1"] r5["5"] r6["6"] r7["7"] r8["8"]
    b2["Block 2"] r9["9"] r10["10"] r11["11"] r12["12"]
    b3["Block 3"] r13["13"] e1["*"] e2["*"] e3["*"]

    style b0 fill:#1f6feb,color:#fff
    style b1 fill:#1f6feb,color:#fff
    style b2 fill:#1f6feb,color:#fff
    style b3 fill:#1f6feb,color:#fff
```

### Part 2 — Index-sequential file (right after it is built)

Records 1–8 fill the two primary blocks. Records 9–13 are larger than the minimum key of block 1, so they form its **sorted overflow chain**.

```mermaid
flowchart TB
    subgraph IDX["🌳 Index zone — one node, n = 2"]
        N["I0 │ key INT_MIN → B0 │ key 5 → B1 │ children: -1, -1"]
    end

    subgraph PRIM["🧱 Primary zone — f = 4 + chain head"]
        B0["B0 │ 1 │ 2 │ 3 │ 4 │ head = -"]
        B1["B1 │ 5 │ 6 │ 7 │ 8 │ head = P0"]
    end

    subgraph OVF["🔗 Overflow zone — f = 1, sorted chain"]
        P0["P0 · 9"] --> P1["P1 · 10"] --> P2["P2 · 11"] --> P3["P3 · 12"] --> P4["P4 · 13"] --> E(["end"])
    end

    N -->|"key < 5"| B0
    N -->|"key ≥ 5"| B1
    B1 -->|"overflow_head"| P0
```

---

## ⚙️ Key algorithms

### Search by key

```mermaid
flowchart TD
    S(["is_find_record(key)"]) --> R["Read index node"]
    R --> C{"key ≥ key1?"}
    C -->|"yes"| BB1["block = address1"]
    C -->|"no"| BB0["block = address0<br/>(key0 = INT_MIN)"]
    BB1 --> RD["Read primary block"]
    BB0 --> RD
    RD --> P{"key in block<br/>and status = A?"}
    P -->|"yes"| F1(["✅ found · primary zone, block, slot"])
    P -->|"no"| CH["walk overflow chain<br/>from overflow_head"]
    CH --> O{"key matches<br/>and status = A?"}
    O -->|"yes"| F2(["✅ found · overflow zone, position"])
    O -->|"no, more links"| CH
    O -->|"end of chain"| NF(["❌ not found"])
```

The search returns a `RecordAddress { zone, block, slot }`. Update and delete use it to jump straight to the record with one `fseek`.

### Ordered insert

```mermaid
flowchart TD
    A(["is_insert_record(record)"]) --> B["Choose block from index"]
    B --> D1{"Key already in the block<br/>or its chain?"}
    D1 -->|"yes, status D"| RE["Overwrite the logically<br/>deleted record"]
    D1 -->|"yes, status A"| ERR(["❌ duplicate key"])
    D1 -->|"no"| POS{"Is there a slot<br/>with a larger key?"}
    POS -->|"no"| OV["Link into the overflow chain<br/>in sorted order"]
    POS -->|"yes, slot i"| SH["Shift slots i.. right<br/>write the record at slot i"]
    SH --> SP["Displaced last record →<br/>sorted overflow chain"]
    SP --> K{"New minimum<br/>of block 1?"}
    K -->|"yes"| UK["Update key1 in index"]
    K -->|"no"| DONE
    UK --> DONE
    OV --> DONE
    RE --> DONE(["Recalculate shares → log INSERT → propagate to Part 1"])
```

**Example** (from the test suite). Inserting `15` into the block `10 │ 20 │ 30 │ 40` gives `10 │ 15 │ 20 │ 30`, and `40` is pushed into the overflow chain of block 0.

### Sorted overflow chain

New records are always **appended physically** at the end of the overflow file. Only the **links** change, so each chain stays sorted and no record is ever moved:

```mermaid
flowchart LR
    subgraph BEFORE["Before — insert key 10"]
        direction LR
        h1(["head"]) --> a1["P0 · 9"] --> b1["P1 · 11"] --> c1(["end"])
    end
    subgraph AFTER["After — new record written at P2"]
        direction LR
        h2(["head"]) --> a2["P0 · 9"] --> n2["P2 · 10"] --> b2["P1 · 11"] --> c2(["end"])
    end
    BEFORE ==> AFTER
```

### Operation pipeline (Part 2 → Part 1)

```mermaid
sequenceDiagram
    actor User
    participant OPS as operations.c
    participant IS as index_sequential.c
    participant SYNC as sync.c
    participant LOG as log.c
    participant SEQ as Sequential file

    User->>OPS: insert / modify / delete
    OPS->>IS: search or ordered insert
    IS-->>OPS: RecordAddress
    OPS->>IS: write record (or status = D)
    OPS->>SYNC: recalculate Part 2 shares
    alt insert
        OPS->>LOG: INSERT
        OPS->>SYNC: sync_insert_into_sequential()
        SYNC->>SEQ: sorted rewrite of all blocks
    else modify
        OPS->>LOG: UPDATE
        OPS->>SYNC: sync_update_sequential()
        SYNC->>SEQ: in-place block rewrite
    else delete
        OPS->>SYNC: sync_delete_from_sequential()
        SYNC->>SEQ: is_deleted = 1
    end
    SYNC->>SEQ: recalculate Part 1 shares (deleted → 0)
```

### Binary log (`f = 6`)

An entry's position is computed directly from its ID: `block = (id − 1) / 6` and `slot = (id − 1) % 6`. On startup the next ID is read from the last block, so numbering continues across runs.

---

## 🚀 Build & run

**Requirements:** a C11 compiler (GCC, Clang or MinGW) and `make`.

```bash
make            # build -> build/store
make run        # build and start
make test       # build and run the end-to-end test suite
make clean
```

Without `make` (for example on Windows with MinGW):

```bash
gcc -std=c11 -Wall -Wextra -Iinclude src/*.c -o store.exe
```

### Quick demo

```text
Main menu → 1  (Part 1)
  2  → data/devices.txt, data/purchases.txt, aggregated.bin
  5                                  # show blocks B0..B3
  3                                  # above-average report
  4                                  # type report → type_report.bin
  0
Main menu → 2  (Part 2)
  2  → store                         # build store_index/primary/overflow.bin
  7                                  # show index, primary and overflow zones
  3                                  # insert a record (propagated to Part 1)
  4                                  # modify a record (propagated to Part 1)
  5                                  # logical delete (propagated to Part 1)
  6                                  # ordered processing by type
  8                                  # log report
```

### Input format

Fields are separated by spaces, and text fields use underscores instead of spaces:

```text
# data/devices.txt     — id  name  brand  type  weight  country  price  in_stock
1 Samsung_Galaxy_S23 Samsung Phone 180 South_Korea 899.99 YES

# data/purchases.txt   — id  device_id  date_time  customer  quantity
1 1 01-01-2025_09:30 Marko_Markovic 2
```

---

## ✅ Testing

`tests/run_tests.sh` drives the real binary through stdin and checks its output. It has **43 checks** in 6 groups:

| Group | What is verified |
|-------|------------------|
| Part 1 | parsing, aggregation, blocking, empty slots, both reports, report file |
| Part 2 layout | index node, primary blocks, overflow chain links |
| Ordered insert | slot shifting, displacement into overflow, sorted chain links, Part 1 order, log, shares |
| Updates | duplicate rejection, logical delete, key reuse, modify in the overflow zone, propagation, log statistics |
| Persistence | selecting existing files, log numbering across runs |
| Robustness | non-numeric input, unknown options, missing files, too little data, clean exit on EOF |

CI runs the suite with GCC and Clang, and again under **AddressSanitizer + UndefinedBehaviorSanitizer** with `halt_on_error`.

---

## 📂 Generated files

| File | Organization | Contents |
|------|--------------|----------|
| `aggregated.bin` *(name chosen by user)* | Sequential, `f = 4` | Aggregated device records sorted by key |
| `type_report.bin` | Unblocked, `f = 1` | Average revenue per unit and total quantity for each type |
| `<name>_index.bin` | Index zone, `n = 2` | `(min key, block address)` pairs and child links |
| `<name>_primary.bin` | Primary zone, `f = 4` | Records plus the head of each block's overflow chain |
| `<name>_overflow.bin` | Overflow zone, `f = 1` | Overflow records with `next` links |
| `log.bin` | Sequential, `f = 6` | Insert and update log |

---

## 🛠️ Tech & concepts

| Area | What is used |
|------|--------------|
| Language | C11, standard library only |
| File I/O | Binary `fread` / `fwrite`, random access with `fseek`, in-place updates with `rb+` |
| Storage | Fixed-size records, blocking factors 1 / 4 / 6, key `0` marks an empty slot |
| Indexing | Tree index node of order 2 with an `INT_MIN` sentinel key |
| Overflow handling | Per-block linked chains sorted by key (indirect chaining) |
| Deletion | Logical (tombstone) deletion in both files, with key reuse |
| Consistency | Propagation between storage structures, recalculation of derived fields, audit log |
| Tooling | Make (with header dependency tracking), Bash test harness, GitHub Actions, ASan/UBSan |

---

## 🎓 What I learned

- How databases store tables physically: **records, blocks and blocking factors**
- How an **index** narrows a lookup down to a single block, and why it needs a sentinel key
- How to keep a static structure ordered under inserts with **record shifting and sorted overflow chains**
- The trade-offs of **logical vs. physical deletion**
- How to keep two storage structures **consistent** with propagation, recalculation and an **audit log**
- How to structure a C project into **modules**, and verify it with **automated tests, sanitizers and CI**

---

<div align="center">

Made by **Aleksandar Veljković** · Databases 1 · 3rd year

</div>
