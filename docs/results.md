# Results

Everything on this page comes from the simulator; [spec.md](spec.md)
describes the model and how it was calibrated. `scripts/reproduce.sh`
regenerates all of these tables into [generated/RESULTS.md](generated/RESULTS.md)
and the figures into [figures/](figures/). If this page and the generated
file ever disagree, trust the generated one. A run with the same seed (1 by
default) always gives the same numbers.

In short: Toasty's results reproduce well. CEIO's mechanisms work as the
paper describes, but its large speedups over the baseline don't show up in
this model. Section 3 goes into why.

## 1. Toasty

These runs use the Toasty testbed settings: a 100 Gbps NIC, one core running
a network function, and 512-byte packets.

### Saturation throughput (Toasty Fig. 7)

This is the highest load each setup handles while losing at most 0.1 % of
packets.

```
ceio_run --testbed=toasty --app=APP --pool=P --ring=4096 [--toasty=full] --saturate=0.001 --warmup-ms=1 --measure-ms=2
```

| App | Default pool (16384, FIFO) | Pool sized to the cache (4096) | Toasty (16384) | Toasty PCIe write hits (default) | Toasty DRAM writes (default) |
|---|---|---|---|---|---|
| NAT | 43.4 Gbps | 50.4 | 52.7 | 0.22 (0.12) | 5.8 GB/s (5.7) |
| L2Fwd | 77.0 | 77.3 | 77.7 | 0.90 (0.10) | 1.0 GB/s (9.8) |
| IDS | 28.1 | 28.1 | 28.5 | 1.00 (0.10) | 0.0 GB/s (3.6) |

The order is the same as in the paper: Toasty does at least as well as a
hand-sized pool, and both do at least as well as the default. For L2Fwd and
IDS the reason is also the same: Toasty uses only 621 and 90 buffers instead
of all 16,384, 90 to 100 % of DMA writes find their buffer already in the
cache, and most dead writebacks go away. NAT is less clean. Its dead
writebacks drop from 31,547 to 425, but at saturation it still touches 6,263
buffers, only 22 % of its DMA writes hit, and its DRAM traffic doesn't fall.

The throughput gains are smaller than in the paper, though: 21 % for NAT and
about 1 % for L2Fwd and IDS, where the paper reports up to 78 % (for IDS). The model has no private L2 cache or
hardware prefetcher, so a wasted writeback only costs DRAM bandwidth here
(spec.md, Sec. 3.5).

### Toasty's two parts (Toasty Fig. 18)

NAT, saturation throughput in Gbps:

| Full Toasty | LIFO pool only | Adaptive refill only | Default |
|---|---|---|---|
| 52.7 | 49.6 | 43.8 | 43.4 |

As in the paper, neither part gets the full gain on its own.

### Bursts (Toasty Table 7)

Bursts of 2048 packets of 512 bytes every millisecond, 8 Gbps on average:

| Default pool (16384) | Small pool (512) | Toasty (16384) |
|---|---|---|
| 0 % dropped | 29.6 % | 0 % |

Toasty keeps the burst tolerance of a large pool, as the paper claims.

## 2. CEIO

These runs use the CEIO testbed: a 200 Gbps link between two machines, an
eRPC-style key-value server with 144-byte requests, and DCTCP on the senders.

### CEIO's mechanisms

The tests in `tests/policy/test_ceio.cpp` check most of these, as trends rather
than exact values. The numbers come from the setups in those tests, so they are
not in the generated tables.

| Claim in the paper | What the model shows |
|---|---|
| Credits stop leaky DMA (Fig. 9) | On an overloaded KV core with a 4096-entry ring, the CPU hit rate goes from 0.29 to 0.46, goodput goes up slightly (15.9 to 16.2 Gbps in 2 ms), and nothing is dropped |
| The slow path is only slow for small messages (Fig. 11) | It reaches 31 % of fast-path throughput at 512 B to 1 KB, 53 % at 2 KB and 100 % at 4 KB |
| The slow path adds some latency (Table 3) | About 1.2 µs on average at low load |
| `async_recv` is faster than `recv` (Sec. 4.2) | 23.9 vs 18.2 Gbps when the slow path is busy |
| Large RDMA messages get pushed to the slow path (Sec. 4.1) | They do for 4 MB messages, and the KV core's hit rate goes from 0.31 to 0.78 with no drops. With 64 KB or 1 MB messages the RDMA flow keeps its credits |
| Buffering on the NIC means no drops (Sec. 3) | Holds in the dynamic, burst and churn runs. In the mixed 6:2 and 4:4 runs the model drops 1,052 and 369 packets, which the real design should not |
| Packets stay in order (Sec. 4.2) | No reordered packets in any CEIO run |

### Dynamic flows (CEIO Fig. 4a and 10a)

Eight KV flows run at first. Every 2 ms, two of them are replaced by LineFS
flows that write over RDMA. The phase columns are KV throughput in Mpps.

```
ceio_run --preset=dynamic --scheme=S --phase-ms=2
```

| Scheme | 8 KV | 6 KV + 2 LineFS | 4 KV + 4 LineFS | P99.9 latency | NIC drops |
|---|---|---|---|---|---|
| Baseline | 30.6 | 22.1 | 12.7 | 510 µs | 4187 |
| HostCC | 23.4 | 15.2 | 10.3 | 510 µs | 1241 |
| ShRing | 35.0 | 41.0 | 28.2 | 265 µs | 771 |
| Toasty | 30.7 | 31.1 | 23.1 | 2147 µs | 1062 |
| CEIO | 16.4 | 21.6 | 12.4 | 1132 µs | 0 |

### Bursts (CEIO Fig. 4b and 10b)

Eight KV flows, plus two extra KV flows on two extra cores in the second and
fourth phases.

```
ceio_run --preset=burst --scheme=S --phase-ms=2
```

| Scheme | 8 KV | +2 burst | 8 KV | +2 burst | P99.9 latency | NIC drops |
|---|---|---|---|---|---|---|
| Baseline | 32.0 | 35.1 | 34.6 | 35.3 | 531 µs | 2572 |
| HostCC | 23.2 | 21.7 | 35.4 | 22.7 | 535 µs | 961 |
| ShRing | 35.4 | 34.6 | 38.6 | 34.4 | 2298 µs | 2393 |
| Toasty | 30.7 | 38.5 | 37.9 | 38.5 | 2161 µs | 1217 |
| CEIO | 16.5 | 25.0 | 29.2 | 20.6 | 1166 µs | 0 |

### Mixed flows (CEIO Table 4)

Eight flows in total, some KV and some LineFS, running steadily. Each cell is
KV Mpps / LineFS Gbps / P99.9 latency in µs.

```
ceio_run --preset=mixed --cpu-flows=N --scheme=S
```

| KV : LineFS | Baseline | HostCC | ShRing | Toasty | CEIO |
|---|---|---|---|---|---|
| 6 : 2 | 25.3 / 46 / 80 | 13.3 / 49 / 44 | 26.9 / 49 / 359 | 23.7 / 49 / 2147 | 21.4 / 49 / 192 |
| 4 : 4 | 16.5 / 96 / 126 | 10.1 / 100 / 44 | 16.5 / 100 / 533 | 16.9 / 100 / 2122 | 14.6 / 100 / 298 |
| 2 : 6 | 7.1 / 141 / 466 | 8.4 / 150 / 69 | 8.0 / 149 / 1107 | 8.2 / 150 / 85 | 8.1 / 149 / 280 |

### How this compares to the paper

Several things agree. The baseline gets worse as LineFS flows replace KV
flows: four KV cores reach 12.7 Mpps when they would manage about 4 Mpps each
on their own. ShRing beats the baseline, as the paper says (up to 1.7x
there). CEIO drops nothing in the dynamic and burst runs, where every other
scheme drops some, and the LineFS flows keep their throughput under it.

The main disagreement is throughput. Here CEIO stays below the baseline,
ShRing and Toasty on KV throughput in almost every case (in the 2:6 mix it is
level with ShRing and Toasty and above the baseline), while the paper reports
2 to 2.9 times more. HostCC also ends up below the baseline in most cases,
where the paper has it up to 1.3 times above.

## 3. Why CEIO's speedups don't reproduce

These are the reasons we found, roughly in order of how much they matter.

**The baseline hardly suffers from leaky DMA here.** DCTCP reacts to drops
quickly enough that each core's backlog stays at a few hundred packets, and
the baseline KV cores keep a cache hit rate of 0.98. CEIO gains by removing
cache misses, and the paper reports 88 % misses for its baseline. We only
see backlogs like that under sustained overload with no congestion control,
and there CEIO does win (hit rate 0.29 to 0.46, with slightly more goodput,
and 20 % more over 50 ms).

**CEIO's congestion trigger trades throughput against latency, and the paper
doesn't give its setting.** CEIO tells the sender to slow down once a flow's
backlog in NIC memory passes some threshold. We limited these notifications
to one per 50 µs per flow and tried a few thresholds with eight KV flows, where
the baseline gets 35.9 Mpps with a median latency of 18 µs:

| Threshold | CEIO | CEIO median latency | CEIO-W | CEIO-W median latency |
|---|---|---|---|---|
| 32 KB | 25.5 Mpps | 2.6 µs | 32.0 Mpps | 7.0 µs |
| 512 KB | 31.5 Mpps | 0.5 ms | 41.4 Mpps | 0.4 ms |
| 2 MB | 39.8 Mpps | 2.7 ms | 47.7 Mpps | 1.1 ms |

So with a large threshold both beat the baseline's throughput, at a much higher
latency. We couldn't find a setting that gives both. We use 32 KB because it matches
the paper's description: slow the sender down as soon as the slow path fills
faster than it drains.

**The slow path is expensive for small packets.** With the NIC-core cost set
to match the paper's Fig. 11, the slow path runs at about a third of the fast
path for KV-sized packets. CEIO's credit total also lets in too many small
packets (spec.md, Sec. 5.4), so more of them overflow to the slow path than
should.

**The paper leaves several details out.** These include how hard the KV
clients push, ring sizes, DCTCP settings, the LineFS message size, and
whether ShRing's shared ring keeps the cores of flows that have left. We
picked values for each (they're in `src/exp/presets.cpp`), and each one
shifts the absolute numbers.

Three of these points line up with what CEIO-W changes: credits that count
buffers but not cache footprint, no say over which buffers get reused, and a
congestion trigger that can't be tuned for both throughput and latency. All
CEIO-W comparisons below are against this simulated CEIO, in the same model.

## 4. CEIO-W

CEIO-W ([ceio-w.md](ceio-w.md)) runs on the same model, workloads and
congestion control as everything else, including CEIO's 32 KB trigger.

### Cache footprint

One KV core with 512-byte packets and a 4096-entry ring, without congestion
control.

| Load | Scheme | Goodput | KV hit rate | PCIe write hits | Dead writebacks | DRAM writes | Buffers used |
|---|---|---|---|---|---|---|---|
| 15 Gbps (below capacity) | CEIO | 15.0 Gbps | 0.995 | 0.10 | 56,456 | 1.85 GB/s | 8,192 |
| 15 Gbps | Toasty | 15.0 | 0.996 | 0.99 | 0 | 0.00 | 71 |
| 15 Gbps | CEIO-W | 15.0 | 0.996 | 0.99 | 0 | 0.00 | 22 |
| 26 Gbps (overloaded) | CEIO | 16.2 | 0.46 | 0.52 | 14,230 | 1.82 | 8,192 |
| 26 Gbps | Toasty | 17.8 | 0.75 | 0.72 | 4 | 0.94 | 6,046 |
| 26 Gbps | CEIO-W | 23.9 | 1.00 | 1.00 | 0 | 0.00 | 848 |

CEIO limits how many packets sit in the cache, but not which buffers they
land in, so it touches all 8,192 of them. Below capacity, Toasty's LIFO pool
does as well as CEIO-W: 71 buffers, the same hit rate and no dead
writebacks. Once the core is overloaded, Toasty's ring fills with unread
packets and nothing stops it from growing, so it touches 6,046 buffers, its PCIe
write hit rate falls to 0.72 and it delivers 17.8 Gbps. CEIO-W stops posting at
its target and sends the excess to on-NIC memory, so it touches 848 buffers and
delivers 23.9 Gbps (34 % more than Toasty, 47 % more than CEIO). All of its
packets take the slow path in this run.

These runs measure 2 ms, and the gaps depend on that. Goodput in Gbps, with
P99.9 latency in brackets:

| Run length | Baseline | CEIO | Toasty | CEIO-W |
|---|---|---|---|---|
| 2 ms | 15.9 (1.1 ms) | 16.2 (1.1 ms) | 17.8 (0.9 ms) | 23.9 (0.4 ms) |
| 10 ms | 16.1 (2.1 ms) | 18.8 (3.1 ms) | 16.5 (2.1 ms) | 24.0 (1.0 ms) |
| 50 ms | 16.1 (2.1 ms) | 19.4 (13.0 ms) | 16.2 (2.1 ms) | 24.0 (4.0 ms) |

Over 50 ms CEIO-W's lead over CEIO falls to 24 % and its lead over Toasty grows
to 48 %. The baseline and Toasty also drop about 36 % of the packets by then.
CEIO and CEIO-W drop nothing, so with no congestion control their backlog, and
their latency, keep growing.

### Throughput in the paper's scenarios

KV Mpps, with P99.9 latency in µs in brackets where it's useful. CEIO-W
dropped no packet in any of these runs; the CEIO model dropped 1,052 and 369
packets at the NIC in the mixed 6:2 and 4:4 runs.

| Scenario | Baseline | HostCC | ShRing | Toasty | CEIO | CEIO-W |
|---|---|---|---|---|---|---|
| Dynamic flows, by phase | 30.6 / 22.1 / 12.7 | 23.4 / 15.2 / 10.3 | 35.0 / 41.0 / 28.2 | 30.7 / 31.1 / 23.1 | 16.4 / 21.6 / 12.4 (1132) | 30.1 / 21.9 / 16.9 (302) |
| Bursts, by phase | 32.0 / 35.1 / 34.6 / 35.3 | 23.2 / 21.7 / 35.4 / 22.7 | 35.4 / 34.6 / 38.6 / 34.4 | 30.7 / 38.5 / 37.9 / 38.5 | 16.5 / 25.0 / 29.2 / 20.6 (1166) | 29.8 / 28.4 / 36.2 / 26.2 (659) |
| Mixed 6:2 | 25.3 | 13.3 | 26.9 | 23.7 | 21.4 | 23.7 |
| Mixed 4:4 | 16.5 | 10.1 | 16.5 | 16.9 | 14.6 | 16.2 |
| Mixed 2:6 | 7.1 | 8.4 | 8.0 | 8.2 | 8.1 | 7.7 |
| 8 KV flows | 35.9 | 34.7 | 36.5 | 31.5 | 25.5 | 32.0 |
| 8 KV flows next to a 100 GB/s memory-heavy program | 2.8 (3255) | 5.4 (10) | 12.0 (696) | 18.1 (1124) | 2.8 (11226) | 24.0 (127) |

CEIO-W does better than CEIO in every row but the 2:6 mix. In the dynamic-flow
scenario it averages 1.38 times CEIO's throughput with about a quarter of its
tail latency.

The clearest result is the run next to a memory-heavy program. With DRAM
close to saturated, every DMA write into a cold buffer has to evict a dirty
line first, and the writeback stalls the PCIe write path. The baseline and
CEIO both fall from about 36 Mpps to 2.8. CEIO-W keeps reusing a small set of
buffers that are already in the cache, so it avoids most of those
writebacks, and it gets 24.0 Mpps. That's 1.3 times Toasty and 2.0 times
ShRing. Only HostCC has a lower tail latency, and it gets there by slowing
the senders down to 5.4 Mpps. During this run CEIO-W's budget fell to its
floor of 128 buffers (16 per queue) and stayed there.

Without memory pressure CEIO-W isn't the best scheme. ShRing and Toasty beat
it in every dynamic and burst phase, and the baseline and ShRing beat it by
12 to 14 % in the plain 8-flow run.
CEIO-W uses CEIO's congestion trigger, which slows senders down more than
necessary, and section 3 showed that changing the threshold moves throughput
around in ways that are hard to predict.

### ShRing's ring size

ShRing's benefit depends on keeping its shared ring small enough to stay in
the cache, so we swept its size. KV Mpps over the whole run, P99.9 in µs,
then NIC drops / reordered packets:

| Scenario | ShRing 256 | ShRing 512 | ShRing 1024 | ShRing 2048 | ShRing 4096 | CEIO-W |
|---|---|---|---|---|---|---|
| Dynamic flows | 22.4 (57) [2475 / 43238] | 26.0 (58) [1332 / 59486] | 31.3 (61) [453 / 112778] | 34.5 (94) [294 / 135968] | 33.9 (265) [771 / 153559] | 22.9 (302) [0 / 0] |
| Bursts | 36.5 (1619) [1455 / 78839] | 36.7 (1661) [1348 / 87085] | 37.8 (1720) [1733 / 106608] | 40.1 (1854) [896 / 133616] | 34.7 (2298) [2393 / 153009] | 29.3 (659) [0 / 0] |
| Mixed 6:2 | 11.2 (45) | 18.2 (46) | 24.5 (61) | 26.5 (136) | 26.9 (359) [2335 / 200924] | 23.7 (468) |
| Mixed 4:4 | 10.8 (46) | 14.8 (47) | 18.2 (98) | 18.9 (216) | 16.5 (533) | 16.2 (432) |
| Mixed 2:6 | 7.4 (85) | 8.3 (88) | 9.5 (231) | 10.1 (493) | 8.0 (1107) | 7.7 (401) |
| 8 KV flows | 31.5 (13) | 32.8 (22) | 33.8 (45) | 35.8 (95) | 36.5 (256) | 32.0 (390) |
| 8 KV flows + 100 GB/s | 24.7 (18) [587 / 64174] | 25.9 (32) [519 / 83853] | 20.0 (363) | 14.3 (440) | 12.0 (696) | 24.0 (127) [0 / 0] |

A ring small enough to stay in the cache (512) beats CEIO-W next to the
memory-heavy program, with a much lower tail, but the same size is far
behind in the mixed runs, and large rings win without pressure but collapse
with it. No size is best everywhere, and every size drops and reorders
packets. CEIO-W needs no sizing, stays within 8 % of the best ShRing's
throughput under pressure, and drops and reorders nothing, but its P99.9 there
is four times higher. The full table, with drops and
reordering for every cell, is in `generated/tables/shring_sizing.csv`.

### Which parts matter

Each row adds or removes one part of CEIO-W. Values are KV Mpps unless
marked otherwise.

| Variant | Overloaded core | Dynamic flows, whole run | Memory pressure |
|---|---|---|---|
| CEIO | 16.2 Gbps | 16.6, 455 K dead writebacks | 2.8 |
| CEIO with warm buffers only | 16.5 | 21.6, 321 K | 13.1 |
| CEIO-W | 23.9 | 22.9, 22 K | 24.0 (P99.9 127 µs) |
| CEIO-W with credits split evenly | 22.4 | 23.2, 66 K | 24.2 (P99.9 115 µs) |
| CEIO-W with a fixed budget of 1536 | 23.9 | 22.8, 17 K | 23.1 (P99.9 236 µs) |
| CEIO-W with a fixed budget equal to CEIO's total | 23.9 | 22.1, 31 K | 20.6 (P99.9 1367 µs) |
| CEIO-W with a fixed budget of 128 | 23.9 | 21.6, 5 K | 24.2 (P99.9 116 µs) |
| CEIO with warm buffers and 128 credits | 23.9 | 19.5, 185 K | 24.5 (P99.9 92 µs) |

Warm buffers alone help CEIO only a little with CEIO's credit total, because
its credits still let the set of buffers grow. The credit count matters as much
as the pool order, though: CEIO with 128 credits matches CEIO-W on the
overloaded core (23.9 Gbps), and with a LIFO pool it gets 24.5 Mpps under
memory pressure, slightly more than CEIO-W. The same setting falls to 19.5
Mpps with 185 K dead writebacks in the dynamic run, and under flow churn it
sends 80 to 99 % of packets to the slow path from 128 flows up (below): a fixed credit count
suits one scenario, while CEIO-W's ring sizes itself. Following demand is worth 7 % on
the overloaded core, where an even split gives one queue the whole budget. The
self-adjusting budget beats a fixed budget of 1536 under memory pressure by
4 % and halves the tail latency, but only because it falls to its floor; a
fixed budget of 128 does as well (24.2 Mpps, P99.9 116 µs), and without
pressure it does better (32.7 Mpps against 32.0, P99.9 106 µs against 390).

### Flow churn (CEIO Fig. 12)

N echo flows share 8 cores. In every time slot a new random set of 16 of
them is active, sending 60 Gbps of 512-byte packets in total, with no
congestion control. Each cell is the share of packets that went through the
slow path, then P99 latency in µs.

| Flows | Slot | Baseline | CEIO (1 s idle timer) | CEIO (idle timer = slot) | CEIO, warm buffers, 128 credits | CEIO-W |
|---|---|---|---|---|---|---|
| 16 | 100 µs | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 |
| 128 | 100 µs | 0 % / 1.4 | 0 % / 1.4 | 81 % / 2.6 | 80 % / 3.5 | 0 % / 1.4 |
| 512 | 100 µs | 0 % / 1.5 | 0 % / 1.5 | 95 % / 2.7 | 93 % / 2.9 | 0 % / 1.5 |
| 2048 | 100 µs | 0 % / 1.5 | 19 % / 2.5 | 98 % / 2.7 | 98 % / 2.8 | 0 % / 1.5 |
| 2048 | 1 ms | 0 % / 1.4 | 28 % / 3.4 | 13 % / 2.5 | 99 % / 2.7 | 0 % / 1.4 |

CEIO gives credits to flows, and that doesn't work well when flows keep
coming and going. With the 1-second idle timer from the paper, idle flows
hold on to their credits; at 2048 flows each one has about 1.5, so active
flows run out and spill to the slow path. Setting the timer to the slot
length frees credits in time, but flows are reactivated round-robin, 32
every 100 µs, which can't keep up, and up to 98 % of packets end up on the
slow path. The CEIO paper reports the same problem.

CEIO-W keeps its credits per receive queue, which is 8 entries here instead
of 2048. It never used the slow path and kept the baseline's latency
everywhere. Throughput was 60 Gbps for every scheme, since the slow path had
enough capacity at this load, so churn only showed up as extra latency.

### Different seeds

Five seeds, KV Mpps as the mean with the lowest and highest in brackets:

| Run | ShRing | Toasty | CEIO | CEIO-W |
|---|---|---|---|---|
| Next to a 100 GB/s memory-heavy program | 13.9 (12.0 to 15.7) | 18.6 (17.8 to 19.4) | 2.8 (2.8 to 2.8) | 24.0 (24.0 to 24.1) |
| Dynamic flows, whole run | 33.9 (33.9 to 33.9) | 28.2 (28.1 to 28.2) | 17.1 (16.6 to 17.6) | 23.0 (22.7 to 23.6) |

The seed only changes memory addresses, not when packets arrive, so these
ranges don't show how sensitive the results are to traffic.

### Caveats

- This is one simulated model. Absolute numbers depend on the calibration in
  spec.md. CEIO-W's gains come mostly from cache and DRAM behaviour that the
  model represents directly, but it has no private L2 or prefetcher, so its
  throughput numbers should be read with care (spec.md, Sec. 3.5).
- Flows that share a receive queue share its credits. A burst on one flow can
  use up the queue's ring and push a fast queue-mate to the slow path; light
  queue-mates stay on the fast path.
- A lossless design cannot keep up with a flow faster than its slow path
  (6.7 Mpps per NIC core here) unless congestion control slows the sender. On
  an overloaded NAT core without congestion control, CEIO and CEIO-W both
  deliver 27.3 Gbps, while Toasty delivers 48.9 Gbps and drops 47 % of the
  packets.
- While a flow returns to the fast path, the NIC holds its new packets
  on-chip. The largest hold in these runs was 886 packets (about 450 KB, in
  the single-core KV run with 512-byte packets).
- CEIO-W needs a NIC that can send a packet to its own memory when a receive
  queue has no buffer left, instead of dropping it. That hasn't been tested on real
  hardware.
- CEIO-W uses CEIO's congestion trigger. A trigger designed for CEIO-W could
  change the comparisons without memory pressure, in either direction.
