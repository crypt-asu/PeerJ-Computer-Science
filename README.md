# LUT-based functional bootstrapping versus Chebyshev polynomial approximation in CKKS: homomorphic logistic regression

Supplementary code, logs and notebook for the PeerJ Computer Science article of the same title
(A. Dumlu, B. A. Ersoy; manuscript 140228).

The study compares **two specific implementations** of the step function of a logistic-regression
classifier under CKKS on the Iris binary task (Iris setosa vs. the rest):

* Python, `desilofhe` 1.13.0: logit scaled by 1/20, lossy bootstrap, then a degree-15 Chebyshev polynomial.
* C++, OpenFHE fork `sec-ckks` (`EvalFuncBootstrap`, LUT with p = 32).

Library, language, ring dimension, security setting and packing differ between the two; the experiments
do not isolate the effect of the activation method (see the manuscript).

## Contents

| Path | What it is |
|---|---|
| `PeerJ_CKKS_RunPod_final.ipynb` | Complete notebook: installs dependencies, writes every source file, builds the OpenFHE fork, runs all experiments. It is stored **without cell outputs**; run it (see below) and save it with outputs. |
| `python/` | The 7 Python scripts written by the notebook (`py_serial5.py`, `py_batch5.py`, `py_serial30.py`, `py_batch30.py`, `k14_degree_scale.py`, `k16_cheb_sweep.py`, `analyse_K16.py`). |
| `cpp/` | The 6 C++ programs written by the notebook (`rr-simd5.cpp`, `rr-serial5.cpp`, `rr-simd30.cpp`, `rr-serial30.cpp`, `k16-lut-sweep.cpp`, `k11-params.cpp`). They are built inside the OpenFHE fork, in `src/pke/examples/`. |
| `third_party/sec-ckks-main.zip` | The OpenFHE fork used (SHA-256 `23c57e8a28188e95819c55cfae86e54b1e551e453f8f6f3f78d075016622f223`). The archive does not contain the git submodules; the notebook clones them (cereal, google-benchmark, google-test) and prints their commit ids. |
| `logs/` | Logs of the runs reported in the manuscript (see the table below). The programs print in Turkish. |
| `MANIFEST_sha256.txt` | SHA-256 of every file in this repository except itself. |
| `requirements.txt` | Python dependencies (`desilofhe` pinned to 1.13.0). |

## The four implementations

| Code | Library | Variant | 5 samples | 30 samples |
|---|---|---|---|---|
| 1 | Python / `desilofhe` | serial (one sample per ciphertext set, one bootstrap per sample) | `py_serial5.py` | `py_serial30.py` |
| 2 | Python / `desilofhe` | batch / SIMD (all samples packed in one set of ciphertexts, one bootstrap) | `py_batch5.py` | `py_batch30.py` |
| 3 | C++ / OpenFHE | batch / SIMD | `rr-simd5.cpp` | `rr-simd30.cpp` |
| 4 | C++ / OpenFHE | serial | `rr-serial5.cpp` | `rr-serial30.cpp` |

Parameters: five-sample C++ runs use ring dimension 8192 with `HEStd_NotSet` (performance measurements only);
thirty-sample C++ runs use 65536 with `HEStd_128_classic` (the OpenFHE ring-dimension check passes; no lattice-estimator
analysis was run, so no 128-bit security claim is made). The `desilofhe` engine is created with `Engine(use_bootstrap=True)`
(ring dimension 65536, 32768 slots, maximum level 26). Full parameter report: `logs/k11-params.log`.

## How to run

The notebook was written for a Linux pod (Ubuntu, root, CPU only, no GPU needed) with Jupyter and
at least 16 GB RAM. Use the same pod for all cells if timings are to be compared.

1. Open `PeerJ_CKKS_RunPod_final.ipynb`.
2. Upload `third_party/sec-ckks-main.zip` to `/workspace` (the notebook prints its SHA-256 and compares it with the value above).
3. Run all cells in order without editing them. The notebook creates `/workspace/work` and `/workspace/logs`,
   installs the system packages and `desilofhe==1.13.0`, writes all sources, builds the C++ programs
   (`rr-simd5`, `rr-serial5`, `rr-simd30`, `rr-serial30`, `k16-lut-sweep`, `k11-params`), runs all experiments,
   analyses the sweeps and packs logs, sources and hashes into `/workspace/PeerJ_outputs.zip`.
4. Save the notebook with its outputs.

Each configuration is executed once; timings are wall-clock times of that execution and run-to-run variance is not characterised.

## Logs and where the manuscript uses them

| Log | Content | Manuscript |
|---|---|---|
| `py_serial5.log`, `py_batch5.log` | Python, 5 samples (serial, batch) | classification table, setup, inference-time tables |
| `py_serial30.log`, `py_batch30.log` | Python, 30 samples | evaluation scope, speed-up (thirty-sample factors), setup times |
| `rr-simd5.log`, `rr-serial5.log` | C++, 5 samples (SIMD, serial) | classification, setup, per-step and per-sample timing tables |
| `rr-simd30.log`, `rr-serial30.log` | C++, 30 samples (SIMD, serial) | evaluation scope, speed-up, setup times, security table |
| `k14_degree_scale.log` | degree and scaling-factor study | Choice of Degree and Scaling Factor |
| `k16_cheb_sweep.log`, `log_python_K16_chebsweep.txt` | Chebyshev decision-boundary sweep (801 logits) | Decision-Boundary Sweep |
| `k16-lut-sweep.log`, `log_cpp_K16_lutsweep.txt` | LUT decision-boundary sweep (681 logits) | Decision-Boundary Sweep |
| `analyse_K16.log` | output of `python/analyse_K16.py` on the two sweep logs | Decision-Boundary Sweep |
| `k11-params.log` | realised OpenFHE parameters (ring dimension, moduli, key distribution) for n = 8192 and n = 65536 | cryptographic-parameter table |
| `environment.txt`, `threads.txt` | pod description and thread settings (252 CPUs visible, `OMP_NUM_THREADS` unset) | experimental-environment table |

## Provenance of the sources

The 13 source files in `python/` and `cpp/` were extracted from the notebook cells and are byte-identical
(SHA-256 compared) to the files that produced the logs; the hashes are in `MANIFEST_sha256.txt`.

## Not covered

* The model is a small logistic regression on four features; no larger dataset was evaluated.
* The security parameters of `desilofhe` are not exposed by its API and are not verified (see the manuscript).
* No license file is included yet; add one before publishing if you want to define the terms of reuse.
