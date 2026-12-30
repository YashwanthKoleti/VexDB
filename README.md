# VexDB

A lightweight C++17 vector database with exact and approximate nearest-neighbor search, multi-collection management, and binary disk persistence.

## Features

- **Collections**: Organize vectors and key-value metadata into named collections with insert, search, update, remove, save, and load operations.
- **Indexes**:
  - **HNSW**: Fast approximate nearest-neighbor search with configurable `M`, `efConstruction`, `efSearch`, and distance metric.
  - **Flat**: Exact brute-force nearest-neighbor search.
- **Distance Metrics**: Cosine, squared L2, and dot product, accelerated with Apple Accelerate (`vDSP`) on macOS and scalar fallback elsewhere (Thinking to add other cpu smid accleration also).
- **Persistence**: Binary serialization to disk per collection.

## Quick Start

```cpp
#include <iostream>
#include "vexdb/vexdb.h"
#include "vexdb/index/hnsw_index.h"

int main() {
    HNSW_index index(DistanceMetric::cosine);
    vexdb::VexDb db("./vexdb_data");
    auto &docs = db.create_collection("docs", &index);

    VectorEntry doc1{{}, {0.8f, 0.2f, 0.1f}, {{"source", "notes.txt"}}};
    VectorEntry doc2{{}, {0.1f, 0.9f, 0.2f}, {{"source", "readme.md"}}};
    docs.insert(1, doc1);
    docs.insert(2, doc2);

    VectorEntry query{{}, {0.75f, 0.25f, 0.1f}, {}};
    for (const auto &[entry, dist] : docs.search(query, 2)) {
        std::cout << "id=" << entry.id << " distance=" << dist << "\n";
    }

    db.save();
    return 0;
}
```

Compile and run on macOS:

```sh
clang++ -std=c++17 -O2 -Iinclude main.cpp src/index/hnsw.cpp src/index/hnsw_disk.cpp -framework Accelerate -o main && ./main
```

## Project Structure

```text
VexDB/
├── include/
│   └── vexdb/
│       ├── vexdb.h
│       ├── collection.h
│       ├── types.h
│       ├── distance/
│       │   ├── distance.h
│       │   ├── cosine_distance.h
│       │   ├── l2_distance.h
│       │   └── dot_prod.h
│       ├── filter/
│       │   └── filter.h
│       ├── index/
│       │   ├── index.h
│       │   ├── flat_index.h
│       │   └── hnsw_index.h
│       └── storage/
│           └── storage.h
├── src/
│   └── index/
│       ├── hnsw.cpp
│       └── hnsw_disk.cpp
└── tests/
    ├── test_vexdb.cpp
    ├── test_hnsw.cpp
    ├── test_flat.cpp
    └── test_distance.cpp
```

## Running Tests

On macOS (link `-framework Accelerate`):

```sh
# Database & Collection test
clang++ -std=c++17 -O2 -Iinclude tests/test_vexdb.cpp src/index/hnsw.cpp src/index/hnsw_disk.cpp -framework Accelerate -o /tmp/test_vexdb && /tmp/test_vexdb

# HNSW index test
clang++ -std=c++17 -O2 -Iinclude tests/test_hnsw.cpp src/index/hnsw.cpp src/index/hnsw_disk.cpp -framework Accelerate -o /tmp/test_hnsw && /tmp/test_hnsw

# Flat index test
clang++ -std=c++17 -O2 -Iinclude tests/test_flat.cpp -framework Accelerate -o /tmp/test_flat && /tmp/test_flat
```

On Linux, omit `-framework Accelerate`:

```sh
g++ -std=c++17 -O2 -Iinclude tests/test_vexdb.cpp src/index/hnsw.cpp src/index/hnsw_disk.cpp -o /tmp/test_vexdb && /tmp/test_vexdb
```
