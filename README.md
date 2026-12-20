# LUT-based functional bootstrapping versus Chebyshev polynomial approximation in CKKS: homomorphic logistic regression

Supplementary code, logs and notebook for the PeerJ Computer Science article of the same title
(manuscript 140228).

**Authors:** Asuman DUMLU, Bayram Ali ERSOY  
**Affiliation:** Department of Mathematics, Yıldız Technical University, Istanbul, Turkey  
**Corresponding author:** Asuman DUMLU, asumandumlu0@gmail.com  
**Journal:** PeerJ Computer Science (under review)

The study compares **two specific implementations** of the step function of a logistic-regression
classifier under CKKS on the Iris binary task (Iris setosa vs. the rest):

* Python, `desilofhe` 1.13.0: logit scaled by 1/20, lossy bootstrap, then a degree-15 Chebyshev polynomial.
* C++, OpenFHE fork `sec-ckks` (`EvalFuncBootstrap`, LUT with p = 32).

Library, language, ring dimension, security setting and packing differ between the two; the experiments
do not isolate the effect of the activation method (see the manuscript).

## Dataset and plaintext model

**Dataset:** Iris (UCI Machine Learning Repository, https://archive.ics.uci.edu/dataset/53/iris), loaded at run time with
`sklearn.datasets.load_iris()`; no data file is needed. It has 150 samples and four features (sepal length, sepal width,
petal length, petal width, in cm). The three-class problem is binarised: *Iris setosa* has label 1, all other samples label 0.

**Preprocessing and training** (as in the manuscript): all 150 samples are standardised with `StandardScaler`
(fitted on the full dataset before the split, so the test samples contribute to the standardisation statistics), then split
80/20 (`random_state=42`). A `LogisticRegression` (`random_state=42`, library defaults) is trained on the training part; its weights
and bias are the fixed model parameters used by all encrypted pipelines. Train and test accuracy are both 1.0000 (30 test samples).
The numerical weights and bias are listed in the manuscript.

## Encrypted inference pipeline

Each implementation evaluates the step function of the logit `w·x + b` on encrypted data without decrypting intermediate values.
The two activation methods are:

* **Chebyshev (Python / `desilofhe`):** the logit is scaled by 1/20, passed through a lossy bootstrap, then a degree-15
  Chebyshev polynomial approximating the step function is evaluated; the decrypted output is a real number that is rounded.
* **LUT (C++ / OpenFHE fork):** the step function is evaluated inside the bootstrapping (`EvalFuncBootstrap`) as a look-up
  table with plaintext modulus p = 32; the decrypted output is a binary value.

The exact steps, levels and parameters of each variant are in the manuscript and in the source files.

## Contents

| Path | What it is |
|---|---|
| `PeerJ_CKKS_RunPod_final.ipynb` | Complete notebook: installs dependencies, writes every source file, builds the OpenFHE fork, runs all experiments. It is stored **without cell outputs**; the outputs of the executed run are provided as the log files in `logs/` (see the table below). |
| `python/` | The 7 Python scripts written by the notebook (`py_serial5.py`, `py_batch5.py`, `py_serial30.py`, `py_batch30.py`, `k14_degree_scale.py`, `k16_cheb_sweep.py`, `analyse_K16.py`). |
| `cpp/` | The 6 C++ programs written by the notebook (`rr-simd5.cpp`, `rr-serial5.cpp`, `rr-simd30.cpp`, `rr-serial30.cpp`, `k16-lut-sweep.cpp`, `k11-params.cpp`). They are built inside the OpenFHE fork, in `src/pke/examples/`. |
| `third_party/sec-ckks-main.zip` | The OpenFHE fork used (SHA-256 `23c57e8a28188e95819c55cfae86e54b1e551e453f8f6f3f78d075016622f223`). The archive does not contain the git submodules; the notebook clones them (cereal, google-benchmark, google-test) and prints their commit ids; the ids of the executed run are in `logs/submodule_commits.txt`. |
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
| `pip_versions.txt` | versions of `desilofhe`, `numpy`, `scikit-learn` and `scipy` installed for the run | experimental-environment table |
| `submodule_commits.txt` | full commit ids of the three submodules fetched for the build (cereal, google-benchmark, google-test) | experimental-environment table |
| `cmake.log` | output of the CMake configuration step of the OpenFHE build (compiler, `WITH_OPENMP: ON`) | experimental-environment table |

## Provenance of the sources

The 13 source files in `python/` and `cpp/` were extracted from the notebook cells and are byte-identical
(SHA-256 compared) to the files that produced the logs; the hashes are in `MANIFEST_sha256.txt`.

`logs/pip_versions.txt` and `logs/submodule_commits.txt` contain the lines printed by the notebook cells that install the
Python dependencies (`pip list`) and that fetch the submodules, copied unchanged from the output of the executed notebook.
`logs/cmake.log` is the CMake configuration output written during the build of the same run.

## Not covered

* The model is a small logistic regression on four features; no larger dataset was evaluated.
* The security parameters of `desilofhe` are not exposed by its API and are not verified (see the manuscript).
* No license file is included in this repository yet.

## Citation

If you use this code, please cite the accompanying article:

> Dumlu, A. and Ersoy, B. A. LUT-Based Functional Bootstrapping versus Chebyshev Polynomial Approximation in CKKS:
> Homomorphic Logistic Regression. *PeerJ Computer Science* (under review; manuscript 140228).

## Use of artificial intelligence

The authors used Claude Sonnet (Anthropic; https://claude.ai) for English-language grammar correction and manuscript editing,
and for assistance in the development and debugging of the Python and C++ source code. All scientific content, experimental
design, and conclusions are entirely the authors' own.

## Third-party components

* **OpenFHE fork `sec-ckks`** (`third_party/sec-ckks-main.zip`): contains the OpenFHE BSD 2-Clause license
  (`sec-ckks-main/LICENSE` inside the archive).
* **`desilofhe` 1.13.0**: subject to the terms of its provider, DESILO Inc. (https://pypi.org/project/desilofhe/).
* **Iris dataset**: UCI Machine Learning Repository, also distributed with scikit-learn.

## Contact

Questions about the code: asumandumlu0@gmail.com.
