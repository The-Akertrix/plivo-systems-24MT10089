# Real-Time UDP Transmission Over Flaky Networks

An implementation of a Forward Error Correction (FEC) mechanism in C designed to survive packet loss, duplicates, and jitter under hostile network relays while adhering to strict bandwidth and delay constraints.

## Requirements
* GCC/Clang compiler
* Python 3.10+ (for test harness)
* Linux/macOS/WSL

## How to Build
Compile the sender and receiver binaries using `make`:
```bash
make
```

## How to Run Tests
Run the evaluation harness on the provided practicing network profiles:

### Profile A (Mild Network Jitter/Loss)
```bash
python3 run.py --profile profiles/A.json --delay_ms 55
```

### Profile B (Moderate Network Jitter/Loss)
```bash
python3 run.py --profile profiles/B.json --delay_ms 98
```

## Documentation Files
* **`NOTES.md`:** Brief overview of the design, recommended grading parameters, and edge case failure modes.
* **`RUNLOG.md`:** A log of the experiments carried out during implementation tuning.
* **`SUMMARY.html`:** An in-depth system architecture and technical summary of the project.
