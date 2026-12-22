# VexDB

A lightweight C++ vector database prototype implementing exact (`flat_index`) and approximate (`HNSW_index`) nearest-neighbor search, binary disk persistence, and modular distance metrics.

## What's Implemented So Far

### Core Types (`include/vexdb/types.h`)
- `VectorEntry`: Stores a `long long id`, `std::vector<float> data`, and `std::vector<std::pair<std::string, std::string>> metadata`.
- `DistanceMetric`: Enum with `cosine` and `l2`.

### Indexes (`include/vexdb/index/`, `src/index/`)
- **`Index`** (`index.h`): Abstract base class defining `insert`, `search`, `update`, `delete_data`, `clear_data`, and `size`.
- **`flat_index`** (`flat_index.h`): Exact brute-force linear scan using `cosine_distance`, with binary `save` and `load`.
- **`HNSW_index`** (`hnsw_index.h`, `hnsw.cpp`, `hnsw_disk.cpp`): Multi-layer HNSW graph index featuring:
  - `search_level`, `neighbours_simple`, and `neighbours_heuristic` (Algorithm 4 with `extendCandidates` / `keepPrunedConnections`).
  - Two-phase graph insertion, `search`, `update`, `delete_data`, and `clear_data`.
  - Binary persistence via `save` / `load` (`save_node`, `load_node`, graph metadata, `table_data`, and `id_to_index`).

### Distance Metrics (`include/vexdb/distance/`)
- **`distance`** (`distance.h`): Abstract metric interface with architecture-guarded SIMD headers (`<immintrin.h>` on x86/x64, `<arm_neon.h>` on ARM NEON).
- **`cosine_distance`** (`cosine_distance.h`): `1.0f - cosine_similarity(a, b)` with a zero-magnitude guard.
- **`l2_distance`** (`l2_distance.h`): Squared Euclidean distance.
- **`dot_prod`** (`dot_prod.h`): `1.0f - dot(a, b)` (includes an in-progress ARM NEON `compute_fast` method).

### Storage (`include/vexdb/storage/storage.h`)
- Binary stream helpers (`write_data` / `read_data`) for trivially copyable primitives, `std::string`, and `VectorEntry` (ID, float vector, and metadata pairs).


## Project Layout

```text
VexDB/
├── include/vexdb/
│   ├── types.h
│   ├── distance/
│   │   ├── distance.h
│   │   ├── cosine_distance.h
│   │   ├── l2_distance.h
│   │   └── dot_prod.h
│   ├── filter/
│   │   └── filter.h
│   ├── index/
│   │   ├── index.h
│   │   ├── flat_index.h
│   │   └── hnsw_index.h
│   └── storage/
│       └── storage.h
├── src/index/
│   ├── hnsw.cpp
│   └── hnsw_disk.cpp
└── tests/
    ├── test_flat.cpp
    └── test_hnsw.cpp
```

## Running Tests

### HNSW Index Test
```sh
clang++ -std=c++17 -O2 tests/test_hnsw.cpp src/index/hnsw.cpp src/index/hnsw_disk.cpp -o /tmp/test_hnsw && /tmp/test_hnsw
```

### Flat Index Test
```sh
clang++ -std=c++17 -O2 tests/test_flat.cpp -o /tmp/test_flat && /tmp/test_flat
```

