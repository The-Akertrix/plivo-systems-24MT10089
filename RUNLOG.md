# Run Log

This log documents the systematic development and tuning of the FEC-based packet recovery protocol to meet the requirements of the flaky network assignment.

## Bandwidth Overhead Target
- Raw stream size = $N \times 160$ bytes.
- Bandwidth cap = 2.0x (including packet headers).
- FEC packet layout: `[seq (4 bytes)] + [current payload (160 bytes)] + [previous payload (160 bytes)]` = 324 bytes.
- Non-FEC packet layout: `[seq (4 bytes)] + [current payload (160 bytes)]` = 164 bytes.
- By omitting FEC every 15th packet (i.e. `seq % 15 == 0`), the average packet size is:
  $$\text{Average Size} = \frac{14 \times 324 + 1 \times 164}{15} \approx 313.33 \text{ bytes}$$
  $$\text{Overhead} = \frac{313.33}{160} \approx 1.96\text{x}$$
  This is strictly below the 2.0x cap.

---

### Experiment 1: Baseline Run
- **Profile:** `profiles/A.json` (loss: 2%, jitter: 10-40ms, dup: 0.5%)
- **Playout Delay:** 60 ms
- **Deadline Miss Rate:** 2.87% (Limit: <= 1.0%)
- **Bandwidth Overhead:** 1.02x (Limit: <= 2.0x)
- **Result:** **INVALID**
- **Changes & Rationale:** None (pure baseline). Every dropped packet is a miss since there is no recovery mechanism.

### Experiment 2: Basic FEC Implementation
- **Profile:** `profiles/A.json`
- **Playout Delay:** 50 ms
- **Deadline Miss Rate:** 0.73%
- **Bandwidth Overhead:** 2.02x
- **Result:** **INVALID** (Overhead exceeded 2.0x cap)
- **Changes & Rationale:** Updated the sender to send the current frame and the previous frame in every UDP packet. Updated the receiver to decode FEC and deliver frames immediately, discarding duplicates.
- **Observations:** Miss rate drops to 0.73%, validating that FEC recovers almost all dropped packets. However, sending FEC on every packet exceeds the 2.0x bandwidth cap due to the 4-byte sequence headers.

### Experiment 3: Optimized FEC (Bandwidth Control)
- **Profile:** `profiles/A.json`
- **Playout Delay:** 50 ms
- **Deadline Miss Rate:** 1.87%
- **Bandwidth Overhead:** 1.96x
- **Result:** **INVALID** (Miss rate exceeded 1.0% cap)
- **Changes & Rationale:** Added logic to omit FEC on every 15th packet to reduce overhead to 1.96x.
- **Observations:** Overhead requirement is satisfied, but miss rate rose to 1.87%. At 50ms delay, if packet $i$ is dropped, we need packet $i+1$ (sent 20ms later) to arrive in time. If packet $i+1$ experiences a delay > 30ms, the recovery is late. With a uniform jitter of 10-40ms, this occurs 33.3% of the time, leading to late playout misses.

### Experiment 4: Delay Tuning on Profile A (60 ms)
- **Profile:** `profiles/A.json`
- **Playout Delay:** 60 ms
- **Deadline Miss Rate:** 0.47%
- **Bandwidth Overhead:** 1.96x
- **Result:** **VALID**
- **Changes & Rationale:** Increased the playout delay to 60ms.
- **Observations:** Misses dropped to 0.47% (well below the 1.0% cap), because the playout window is wide enough to tolerate the 20ms transmission interval of the redundant packet plus the network jitter.

### Experiment 5: Delay Optimization on Profile A (55 ms)
- **Profile:** `profiles/A.json`
- **Playout Delay:** 55 ms
- **Deadline Miss Rate:** 0.67%
- **Bandwidth Overhead:** 1.96x
- **Result:** **VALID**
- **Changes & Rationale:** Tuned playout delay down to 55ms to minimize latency.
- **Observations:** Remains valid with a miss rate of 0.67%. This is the optimal delay for Profile A.

### Experiment 6: Initial Test on Profile B (95 ms)
- **Profile:** `profiles/B.json` (loss: 5%, jitter: 20-80ms, dup: 1%)
- **Playout Delay:** 95 ms
- **Deadline Miss Rate:** 1.13%
- **Bandwidth Overhead:** 1.96x
- **Result:** **INVALID** (Miss rate > 1.0%)
- **Changes & Rationale:** Tested the optimized FEC implementation on Profile B.
- **Observations:** 1.13% miss rate. With a maximum delay of 80ms, a redundant packet sent 20ms later requires at least $20 + 80 = 100$ ms playout delay to guarantee recovery. At 95ms delay, some FEC packets arrive late.

### Experiment 7: Delay Tuning on Profile B (98 ms)
- **Profile:** `profiles/B.json`
- **Playout Delay:** 98 ms
- **Deadline Miss Rate:** 0.87%
- **Bandwidth Overhead:** 1.96x
- **Result:** **VALID**
- **Changes & Rationale:** Increased the playout delay to 98ms.
- **Observations:** Miss rate drops to 0.87%, making the run valid. This provides the minimum valid latency for Profile B.

### Experiment 8: Verification on Profile B (100 ms)
- **Profile:** `profiles/B.json`
- **Playout Delay:** 100 ms
- **Deadline Miss Rate:** 0.80%
- **Bandwidth Overhead:** 1.96x
- **Result:** **VALID**
- **Changes & Rationale:** Checked 100ms playout delay for extra margin.
- **Observations:** Solid 0.80% miss rate, confirming stability.
