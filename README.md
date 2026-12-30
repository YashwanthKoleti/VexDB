# VexDB

A lightweight C++ vector database prototype implementing exact (`flat_index`) and approximate (`HNSW_index`) nearest-neighbor search, binary disk persistence, and Apple Accelerate–accelerated distance metrics.

## What's Implemented So Far

### Core Types (`include/vexdb/types.h`)
- `VectorEntry`: Stores a `long long id`, `std::vector<float> data`, and `std::vector<std::pair<std::string, std::string>> metadata`.
- `DistanceMetric`: Enum with `cosine`, `l2`, and `dot_prod`.

### Indexes (`include/vexdb/index/`, `src/index/`)
- **`Index`** (`index.h`): Abstract base interface (`insert`, `search`, `update`, `delete_data`, `clear_data`, `size`).
- **`flat_index`** (`flat_index.h`): Exact brute-force linear scan using cosine distance, with binary `save` and `load`.
- **`HNSW_index`** (`hnsw_index.h`, `hnsw.cpp`, `hnsw_disk.cpp`): Multi-layer HNSW approximate nearest-neighbor index supporting:
  - Configurable distance metric (`DistanceMetric::cosine` or `DistanceMetric::l2`).
  - Heuristic and simple neighbor selection, two-phase insertion, `search`, `update`, `delete_data`, and `clear_data`.
  - Binary disk persistence via `save` and `load`.

### Distance Metrics (`include/vexdb/distance/`)
- **`Distance`** (`distance.h`): Base interface with hardware-accelerated `compute` on Apple platforms (via Accelerate `vDSP`) and a portable scalar `compute_single_thread` fallback.
- **`cosine_distance`** (`cosine_distance.h`): `1.0f - cosine_similarity(a, b)`.
- **`l2_distance`** (`l2_distance.h`): Squared Euclidean distance.
- **`dot_prod`** (`dot_prod.h`): `1.0f - dot(a, b)`.

### Storage (`include/vexdb/storage/storage.h`)
- Binary stream helpers (`write_data` / `read_data`) for trivially copyable primitives, `std::string`, and `VectorEntry` (ID, float vector, and metadata pairs).

### Filtering (`include/vexdb/filter/filter.h`)
- **`Filter`**: Abstract base interface with `constraints` and `filter(vector<VectorEntry>&)` (work in progress).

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
    ├── test_distance.cpp
    ├── test_flat.cpp
    └── test_hnsw.cpp
```

## Running Tests

On macOS, link against `-framework Accelerate`:

### HNSW Index Test (500 vectors, 256-D)
```sh
clang++ -std=c++17 -O2 -framework Accelerate tests/test_hnsw.cpp src/index/hnsw.cpp src/index/hnsw_disk.cpp -o /tmp/test_hnsw && /tmp/test_hnsw
```

### Flat Index Test (100 vectors, 16-D)
```sh
clang++ -std=c++17 -O2 -framework Accelerate tests/test_flat.cpp -o /tmp/test_flat && /tmp/test_flat
```

As needed in future other cpu architecture smit instrution sets can be written.