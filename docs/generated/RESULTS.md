# Generated results

Made by `python -m ceiosim`, so please don't edit it by hand. The discussion of these numbers is in docs/results.md.

## Toasty Fig. 7 and 18: saturation throughput (at most 0.1 % loss)

### Toasty Fig. 7: saturation throughput, PCIe write hits and DRAM writes

| App | Config | Gbps | PCIe write hit | Dead writebacks | DRAM writes GB/s | Buffers touched |
|---|---|---|---|---|---|---|
| nat | Default (16384 FIFO) | 43.4 | 0.12 | 31547 | 5.71 | 16384 |
| nat | Pool sized to DDIO (4096) | 50.4 | 0.25 | 8260 | 5.31 | 4096 |
| nat | Toasty | 52.7 | 0.22 | 425 | 5.80 | 6263 |
| l2fwd | Default (16384 FIFO) | 77.0 | 0.10 | 300095 | 9.76 | 16384 |
| l2fwd | Pool sized to DDIO (4096) | 77.3 | 0.12 | 293105 | 9.55 | 4096 |
| l2fwd | Toasty | 77.7 | 0.90 | 20659 | 1.02 | 621 |
| ids | Default (16384 FIFO) | 28.1 | 0.10 | 109772 | 3.57 | 16384 |
| ids | Pool sized to DDIO (4096) | 28.1 | 0.12 | 106721 | 3.47 | 4096 |
| ids | Toasty | 28.5 | 1.00 | 6 | 0.00 | 90 |

### Toasty Fig. 18: Toasty's two parts (NAT, saturation Gbps)

| Toasty, full | LIFO pool only | Adaptive refill only | Default |
|---|---|---|---|
| 52.7 | 49.6 | 43.8 | 43.4 |

![Toasty Fig. 7 and 18: saturation throughput (at most 0.1 % loss)](../figures/toasty_saturation.png)

## Toasty Table 7: drops during bursts

### Toasty Table 7: drops during bursts of 2048 packets (NAT)

| Default (16384) | Small pool (512) | Toasty (16384) |
|---|---|---|
| 0.00 % | 29.61 % | 0.00 % |

## CEIO Fig. 4a and 10a: dynamic flows

### Dynamic flow distribution: 8 KV → 6 KV + 2 LineFS → 4 KV + 4 LineFS

| Scheme | Phase 0 | Phase 1 | Phase 2 | P99.9 µs | NIC drops | Reordered |
|---|---|---|---|---|---|---|
| Baseline | 30.6 | 22.1 | 12.7 | 509.6 | 4187 | 0 |
| HostCC | 23.4 | 15.2 | 10.3 | 509.6 | 1241 | 0 |
| ShRing | 35.0 | 41.0 | 28.2 | 265.3 | 771 | 153559 |
| Toasty | 30.7 | 31.1 | 23.1 | 2147.5 | 1062 | 0 |
| CEIO | 16.4 | 21.6 | 12.4 | 1132.5 | 0 | 0 |
| CEIO-W | 30.1 | 21.9 | 16.9 | 302.0 | 0 | 0 |

![CEIO Fig. 4a and 10a: dynamic flows](../figures/ceio_dynamic.png)

## CEIO Fig. 4b and 10b: bursts

### Network burst: 8 KV, + 2 burst KV flows in phases 1 and 3

| Scheme | Phase 0 | Phase 1 | Phase 2 | Phase 3 | P99.9 µs | NIC drops | Reordered |
|---|---|---|---|---|---|---|---|
| Baseline | 32.0 | 35.1 | 34.6 | 35.3 | 530.6 | 2572 | 0 |
| HostCC | 23.2 | 21.7 | 35.4 | 22.7 | 534.8 | 961 | 0 |
| ShRing | 35.4 | 34.6 | 38.6 | 34.4 | 2298.5 | 2393 | 153009 |
| Toasty | 30.7 | 38.5 | 37.9 | 38.5 | 2160.7 | 1217 | 0 |
| CEIO | 16.5 | 25.0 | 29.2 | 20.6 | 1166.0 | 0 | 0 |
| CEIO-W | 29.8 | 28.4 | 36.2 | 26.2 | 658.5 | 0 | 0 |

![CEIO Fig. 4b and 10b: bursts](../figures/ceio_burst.png)

## CEIO Table 4: mixed flows

### CEIO Table 4: KV Mpps / LineFS Gbps / P99.9 µs

| CPU : bypass | Baseline | HostCC | ShRing | Toasty | CEIO | CEIO-W |
|---|---|---|---|---|---|---|
| 6 : 2 | 25.3 / 46 / 80 | 13.3 / 49 / 44 | 26.9 / 49 / 359 | 23.7 / 49 / 2147 | 21.4 / 49 / 192 | 23.7 / 50 / 468 |
| 4 : 4 | 16.5 / 96 / 126 | 10.1 / 100 / 44 | 16.5 / 100 / 533 | 16.9 / 100 / 2122 | 14.6 / 100 / 298 | 16.2 / 100 / 432 |
| 2 : 6 | 7.1 / 141 / 466 | 8.4 / 150 / 69 | 8.0 / 149 / 1107 | 8.2 / 150 / 85 | 8.1 / 149 / 280 | 7.7 / 149 / 401 |

![CEIO Table 4: mixed flows](../figures/ceio_mixed.png)

## 8 KV flows with and without a 100 GB/s memory co-runner

### Memory pressure: KV Mpps (P99.9 µs)

| Co-runner | Baseline | HostCC | ShRing | Toasty | CEIO | CEIO-W |
|---|---|---|---|---|---|---|
| none | 35.9 (189) | 34.7 (6) | 36.5 (256) | 31.5 (2137) | 25.5 (306) | 32.0 (390) |
| 100 GB/s | 2.8 (3255) | 5.4 (10) | 12.0 (696) | 18.1 (1124) | 2.8 (11226) | 24.0 (127) |

![8 KV flows with and without a 100 GB/s memory co-runner](../figures/memory_pressure.png)

## ShRing shared-ring size against CEIO-W (whole-run KV Mpps)

### ShRing ring size vs CEIO-W: KV Mpps (P99.9 µs) [drops / reordered]

| Scenario | ShRing 256 | ShRing 512 | ShRing 1024 | ShRing 2048 | ShRing 4096 | CEIO-W |
|---|---|---|---|---|---|---|
| dynamic | 22.4 (57) [2475 / 43238] | 26.0 (58) [1332 / 59486] | 31.3 (61) [453 / 112778] | 34.5 (94) [294 / 135968] | 33.9 (265) [771 / 153559] | 22.9 (302) [0 / 0] |
| burst | 36.5 (1619) [1455 / 78839] | 36.7 (1661) [1348 / 87085] | 37.8 (1720) [1733 / 106608] | 40.1 (1854) [896 / 133616] | 34.7 (2298) [2393 / 153009] | 29.3 (659) [0 / 0] |
| mixed 6:2 | 11.2 (45) [891 / 32625] | 18.2 (46) [740 / 76291] | 24.5 (61) [588 / 153638] | 26.5 (136) [1079 / 177533] | 26.9 (359) [2335 / 200924] | 23.7 (468) [0 / 0] |
| mixed 4:4 | 10.8 (46) [269 / 56200] | 14.8 (47) [412 / 87241] | 18.2 (98) [699 / 115300] | 18.9 (216) [368 / 122413] | 16.5 (533) [1026 / 109661] | 16.2 (432) [0 / 0] |
| mixed 2:6 | 7.4 (85) [276 / 34131] | 8.3 (88) [737 / 37765] | 9.5 (231) [2190 / 43443] | 10.1 (493) [1153 / 46796] | 8.0 (1107) [2599 / 37515] | 7.7 (401) [0 / 0] |
| 8 KV | 31.5 (13) [340 / 60783] | 32.8 (22) [649 / 79217] | 33.8 (45) [702 / 90743] | 35.8 (95) [986 / 127817] | 36.5 (256) [1984 / 178433] | 32.0 (390) [0 / 0] |
| 8 KV + 100 GB/s | 24.7 (18) [587 / 64174] | 25.9 (32) [519 / 83853] | 20.0 (363) [2043 / 85739] | 14.3 (440) [3972 / 95918] | 12.0 (696) [4825 / 87221] | 24.0 (127) [0 / 0] |

## Cache footprint (one KV core, 4096 ring, no CC)

### Cache footprint

| Load | Scheme | Goodput Gbps | KV hit | PCIe write hit | Dead writebacks | DRAM writes GB/s | Buffers touched | P99.9 µs |
|---|---|---|---|---|---|---|---|---|
| 15 Gbps | Baseline | 15.0 | 1.00 | 0.10 | 56456 | 1.85 | 8192 | 1.26 |
| 15 Gbps | CEIO | 15.0 | 1.00 | 0.10 | 56456 | 1.85 | 8192 | 1.26 |
| 15 Gbps | Toasty | 15.0 | 1.00 | 0.99 | 0 | 0 | 71 | 1.26 |
| 15 Gbps | CEIO-W | 15.0 | 1.00 | 0.99 | 0 | 0 | 22 | 1.25 |
| 26 Gbps | Baseline | 15.9 | 0.29 | 0.39 | 15631 | 2.82 | 8192 | 1110.2 |
| 26 Gbps | CEIO | 16.2 | 0.46 | 0.52 | 14230 | 1.82 | 8192 | 1088.6 |
| 26 Gbps | Toasty | 17.8 | 0.75 | 0.72 | 4 | 0.94 | 6046 | 868.2 |
| 26 Gbps | CEIO-W | 23.9 | 1.00 | 1.00 | 0 | 0.00 | 848 | 370.2 |

![Cache footprint (one KV core, 4096 ring, no CC)](../figures/footprint.png)

## CEIO-W ablation

### CEIO-W ablation

| Variant | Overload Gbps | Dynamic KV Mpps | Dynamic dead writebacks | Pressure KV Mpps | Pressure P99.9 µs |
|---|---|---|---|---|---|
| CEIO | 16.2 | 16.6 | 454901 | 2.81 | 11225.5 |
| CEIO + warm buffers only | 16.5 | 21.6 | 321211 | 13.1 | 931.1 |
| CEIO-W (all mechanisms) | 23.9 | 22.9 | 21948 | 24.0 | 127.4 |
| CEIO-W, equal split instead of adaptive allocation | 22.4 | 23.2 | 66234 | 24.2 | 114.8 |
| CEIO-W, fixed budget | 23.9 | 22.8 | 17378 | 23.1 | 235.9 |
| CEIO-W, static Eq. (1) budget | 23.9 | 22.1 | 31127 | 20.6 | 1367.0 |
| CEIO + warm buffers, 128 credits | 23.9 | 19.5 | 184756 | 24.5 | 91.8 |
| CEIO-W, fixed budget of 128 | 23.9 | 21.6 | 4794 | 24.2 | 115.9 |

## Flow churn ([CEIO] Fig. 12)

### Flow churn: slow-path share % / P99 µs (16 active flows, 60 Gbps)

| Flows | Slot | Baseline | CEIO | CEIO (idle timer = slot) | CEIO + warm buffers, 128 credits | CEIO-W |
|---|---|---|---|---|---|---|
| 16 | 100 µs | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 |
| 128 | 100 µs | 0 % / 1.4 | 0 % / 1.4 | 81 % / 2.6 | 80 % / 3.5 | 0 % / 1.4 |
| 512 | 100 µs | 0 % / 1.5 | 0 % / 1.5 | 95 % / 2.7 | 93 % / 2.9 | 0 % / 1.5 |
| 1024 | 100 µs | 0 % / 1.5 | 0 % / 1.5 | 97 % / 2.6 | 97 % / 2.7 | 0 % / 1.4 |
| 2048 | 100 µs | 0 % / 1.5 | 19 % / 2.5 | 98 % / 2.7 | 98 % / 2.8 | 0 % / 1.5 |
| 16 | 1000 µs | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 | 0 % / 1.4 |
| 128 | 1000 µs | 0 % / 1.5 | 0 % / 1.5 | 8 % / 2.4 | 82 % / 3.5 | 0 % / 1.5 |
| 512 | 1000 µs | 0 % / 1.5 | 0 % / 1.5 | 10 % / 2.5 | 93 % / 3.0 | 0 % / 1.5 |
| 1024 | 1000 µs | 0 % / 1.5 | 0 % / 1.5 | 8 % / 2.5 | 98 % / 2.7 | 0 % / 1.5 |
| 2048 | 1000 µs | 0 % / 1.4 | 28 % / 3.4 | 13 % / 2.5 | 99 % / 2.7 | 0 % / 1.4 |

![Flow churn ([CEIO] Fig. 12)](../figures/flow_churn.png)

## Different seeds

### Different seeds: KV Mpps mean (lowest to highest)

Seeds: 1, 2, 3, 4, 5.

| Case | Toasty | CEIO | CEIO-W |
|---|---|---|---|
| pressure | 18.6 (17.8 to 19.4) | 2.8 (2.8 to 2.8) | 24.0 (24.0 to 24.1) |
| dynamic | 28.2 (28.1 to 28.2) | 17.1 (16.6 to 17.6) | 23.0 (22.7 to 23.6) |
