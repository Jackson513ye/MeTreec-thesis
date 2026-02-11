<h1 align="center">
  <img src="MeTreec_logo.jpg" alt="MeTreec" height="28" />&nbsp;MeTreec
</h1>

<p align="center">
  <strong>An end-to-end pipeline for individual tree point-cloud analysis</strong>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-17-blue" />
  <img src="https://img.shields.io/badge/CMake-%E2%89%A5%203.14-blue" />
  <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20macOS%20%7C%20Linux-green" />
  <img src="https://img.shields.io/badge/License-GPL--3.0-orange" />
</p>

---

MeTreec takes a pre-segmented single-tree point cloud (`.xyz` or `.ply`, Z-up) and runs a fully automated pipeline:

> **3-D Reconstruction → Mesh Hole-Filling → Skeleton Leaf-Node Filtering → Structural Metric Extraction → Report Generation**

All key forestry metrics — **tree height**, **DBH**, **crown radius (CR)**, **crown depth (CD)**, and **volume / surface area** — are computed and exported as per-tree JSON reports and a batch CSV summary.

## Features

- **One command, full pipeline** — point cloud in, metrics out.
- **Flexible input** — accepts both `.xyz` and `.ply` point cloud formats.
- **Modular build** — enable or disable `preprocessing`, `metric`, `pipeline`, and `AdTree` independently via CMake options.
- **Robust geometry** — CGAL-based mesh repair, convex-hull crown analysis, and watertight volume computation.
- **Comprehensive output** — reconstructed meshes (`.obj`), filtered skeleton nodes (`.xyz` / `.ply`), per-tree JSON, and batch CSV.

## Repository Structure

```
MeTreec/
├── CMakeLists.txt                  # Top-level build: module toggles, install & export
├── README.md
├── analysis/
│   ├── preprocessing/              # Mesh hole-filling & skeleton leaf-node filtering
│   │   ├── include/preprocessing/
│   │   └── src/
│   └── metric/                     # Metric computation (height, DBH, CR, CD, volume)
│       ├── include/metric/
│       └── src/
├── pipeline/                       # CLI entry point — orchestrates the full pipeline
│   └── src/main.cpp
├── reconstruction/
│   └── AdTree/                     # Bundled AdTree (Du et al., 2019)
└── data/
    └── input/                      # Sample point clouds (FOR-species20K)
```

## Prerequisites

| Dependency | Version |
|------------|---------|
| C++ compiler | C++17 support required |
| CMake | ≥ 3.14 |
| CGAL | ≥ 5.x recommended |
| Boost | required by CGAL |
| Eigen3 | required by CGAL |

<details>
<summary><b>Ubuntu / Debian</b></summary>

```bash
sudo apt update
sudo apt install -y build-essential cmake libboost-all-dev libcgal-dev libeigen3-dev
```
</details>

<details>
<summary><b>macOS (Homebrew)</b></summary>

```bash
brew install cmake boost cgal eigen
```
</details>

## Building

### 1. Build MeTreec

```bash
mkdir -p build && cd build
cmake .. \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_PREPROCESSING=ON \
  -DBUILD_METRIC=ON \
  -DBUILD_PIPELINE=ON \
  -DBUILD_ADTREE=OFF
cmake --build . -j$(nproc)
```

### 2. Build the bundled AdTree (separately)

```bash
cd reconstruction/AdTree
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
```

> **Tip:** You can also point the pipeline to an externally built AdTree binary with `--adtree-exe`.

## Usage

### Default mode (zero arguments)

```bash
./bin/TreePipeline
```

Uses the built-in default paths:

| Purpose | Path |
|---------|------|
| Input point clouds | `data/input/` |
| Reconstructed models | `data/output/models/` |
| Reports | `data/output/report/` |
| Intermediate files | `data/temp/` |

### Custom mode

```bash
./bin/TreePipeline <input_path> <output_dir> [options]
```

| Option | Description |
|--------|-------------|
| `--adtree-exe <path>` | Path to the AdTree executable |
| `--no-fill` | Skip mesh hole-filling |
| `--max-hole-size <n>` | Maximum hole size to fill |
| `--no-skeleton` | Skip skeleton processing |
| `--no-volume` | Skip volume computation |
| `--no-crown` | Skip crown metrics |
| `--filter-ratio <r>` | Leaf-node filter ratio (default: 0.15) |
| `--verbose` | Enable verbose logging |
| `--help`, `-h` | Show help message |

## Pipeline Steps

```
┌──────────────┐    ┌────────────────┐    ┌──────────────────┐    ┌────────────────┐    ┌────────────┐
│  Input Cloud │───▸│ AdTree Recon.  │───▸│  Mesh Hole-Fill  │───▸│ Skeleton Filter│───▸│  Metrics   │
│  .xyz / .ply │    │ branches + skel│    │  (CGAL)          │    │ leaf nodes     │    │  + Reports │
└──────────────┘    └────────────────┘    └──────────────────┘    └────────────────┘    └────────────┘
```

## Output

For an input file `03998.xyz`, the pipeline produces:

| Category | Files |
|----------|-------|
| **Models** | `03998_branches.obj`, `03998_branches_filled.obj` |
| **Skeleton** | `03998_skeleton.ply`, `03998_filtered.xyz` / `.ply` |
| **Reports** | `03998_<timestamp>.json`, `summary_<timestamp>.csv` |

<details>
<summary><b>Example JSON report</b></summary>

```json
{
  "tree_info": {
    "id": "03998",
    "processing_time": "2025-06-01 14:32:10",
    "software": "MeTreec Pipeline v1.0"
  },
  "metrics": {
    "height": 18.530,
    "h0_crown_base": 8.950,
    "crown_depth": 9.580,
    "dbh": {
      "value_cm": 28.41,
      "method": "composite_diameter"
    },
    "crown": {
      "radius": 3.250,
      "diameter": 6.500,
      "max_width": 7.120,
      "min_width": 5.840,
      "aspect_ratio": 1.22
    },
    "volume": {
      "value_m3": 0.840,
      "surface_area_m2": 12.730,
      "mesh_closed": true
    }
  }
}
```
</details>

## Metric Computation Methods

| Metric | Symbol | Method |
|--------|--------|--------|
| **Tree height** | *h_t* | Mean Z of the top-*N* filtered leaf nodes |
| **Crown base height** | *h_0* | Mean Z of the bottom-5 filtered leaf nodes |
| **Crown depth** | *CD* | *CD = h_t − h_0* |
| **Crown radius** | *CR* | Convex hull + minimum enclosing circle of XY-projected leaf nodes |
| **DBH** | — | Cross-sectional slicing at 1.3 / 1.0 / 0.7 m with multi-stem detection; improved from Fan et al. (2020) and Bauwens et al. (2021) |
| **Volume** | *V* | Signed volume of the CGAL-repaired watertight mesh |

## Troubleshooting

| Symptom | Solution |
|---------|----------|
| `AdTree not found` | Build the bundled AdTree or pass `--adtree-exe <path>` |
| Volume is 0 | Check hole-filling; try increasing `--max-hole-size` |
| DBH computation fails | Multi-stem or insufficient data at breast height — inspect the mesh |
| Abnormal height values | Verify that the input point cloud is Z-up with no ground/background points |

## Data

Sample point clouds in `data/input/` are sourced from the **FOR-species20K** dataset (Puliti et al., 2025).

> **Input requirement:** Each file must contain a *single*, pre-segmented tree with the Z-axis pointing up. Remove ground, vegetation, and other background points before processing.

## References

- Bauwens, S., Ploton, P., Fayolle, A., et al. (2021). A 3D approach to model the taper of irregular tree stems: Making plots biomass estimates comparable in tropical forests. *Ecological Applications*, 31(8), e02451.
- Du, S., Lindenbergh, R., Ledoux, H., Stoter, J., & Nan, L. (2019). AdTree: Accurate, Detailed, and Automatic Modelling of Laser-Scanned Trees. *Remote Sensing*, 11(18), 2074.
- Fan, G., Nan, L., Chen, F., Dong, Y., Wang, Z., Li, H., & Chen, D. (2020). A New Quantitative Approach to Tree Attributes Estimation Based on LiDAR Point Clouds. *Remote Sensing*, 12(11), 1779.
- Puliti, S., Lines, E. R., Müllerová, J., et al. (2025). Benchmarking tree species classification from proximally sensed laser scanning data: Introducing the FOR-species20K dataset. *Methods in Ecology and Evolution*, 16(4), 801–818.

## License

This project is licensed under the [GPL-3.0 License](LICENSE).
