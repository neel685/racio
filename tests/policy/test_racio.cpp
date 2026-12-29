// RaCIO (docs/racio.md): correctness invariants and the research claims,
// each checked against CEIO under the same model.

#include <gtest/gtest.h>

#include <stdexcept>

#include "ceio/exp/experiment.hpp"
#include "ceio/exp/presets.hpp"

namespace ceio::exp {
namespace {

/// One KV core, 512 B requests, 4096-entry ring, no congestion control.
Scenario kv(double gbps, Scheme scheme) {
  Scenario s = ceio_testbed();
  s.warmup = kMillisecond;
  s.measure = 2 * kMillisecond;
  QueueSetup q;
  q.app = host::AppProfile::kv();
  q.ring_size = 4096;
  q.pool_buffers = 8192;
  s.queues.push_back(q);
  FlowSetup f;
  f.spec.id = 1;
  f.spec.packet_bytes = 512;
  f.spec.message_bytes = 512;
  f.spec.traffic.rate_gbps = gbps;
  s.flows.push_back(f);
  SchemeOptions o;
  o.dctcp = false;
  apply_scheme(s, scheme, o);
  return s;
}

/// One echo core (fast per packet), 512 B packets, no congestion control.
Scenario echo(double gbps, Scheme scheme) {
  Scenario s = kv(gbps, scheme);
  s.queues[0].app = host::AppProfile::echo();
  return s;
}

/// Eight KV cores with DCTCP sharing the host with a 100 GB/s memory co-runner.
Scenario pressured(Scheme scheme) {
  Scenario s = ceio_mixed_flows(scheme, 8);
  s.warmup = kMillisecond;
  s.measure = 3 * kMillisecond;
  s.pressure.gbytes_per_s = 100;
  return s;
}

}  // namespace

TEST(Racio, BelowCapacityReusesAHandfulOfWarmBuffers) {
  // Cache footprint: same throughput as CEIO, but the address footprint collapses and with it
  // the write-allocate misses and wasted writebacks CEIO's credits do not bound.
  const Results ceio = run(kv(15, Scheme::kCeio)), w = run(kv(15, Scheme::kRacio));
  EXPECT_NEAR(w.goodput_gbps, ceio.goodput_gbps, 0.1);
  EXPECT_EQ(ceio.queues[0].distinct_buffers_used, 8192u);
  EXPECT_LT(w.queues[0].distinct_buffers_used, 64u);
  EXPECT_GT(w.io_write_hit_rate, 0.95);
  EXPECT_LT(ceio.io_write_hit_rate, 0.2);
  EXPECT_LT(w.cache.dead_writebacks, ceio.cache.dead_writebacks / 100 + 1);
  EXPECT_EQ(w.reordered + w.drops_nic, 0u);
}

TEST(Racio, OverloadKeepsFootprintBoundedAndOutperformsCeio) {
  const Results ceio = run(kv(26, Scheme::kCeio)), w = run(kv(26, Scheme::kRacio));
  EXPECT_GT(w.goodput_gbps, 1.3 * ceio.goodput_gbps);
  EXPECT_GT(w.queues[0].llc_read_hit_rate, 0.95);
  EXPECT_GT(w.io_write_hit_rate, 0.9);
  EXPECT_LT(w.queues[0].distinct_buffers_used, 2048u);
  EXPECT_LE(w.ceio.racio_max_in_use, w.ceio_total_credits);  // footprint never exceeds Eq. (1)
  EXPECT_LT(w.latency.p999_us, ceio.latency.p999_us);
  EXPECT_EQ(w.reordered, 0u);  // ring-empty switches keep arrival order
  EXPECT_EQ(w.drops_nic, 0u);  // still elastic: nothing dropped
}

TEST(Racio, AdaptiveAllocationBeatsEqualSplitUnderOverload) {
  // Ablation: an equal split hands the single flow the whole budget, so its
  // ring (and footprint) grows far beyond what its consumption needs.
  Scenario equal = kv(26, Scheme::kRacio);
  equal.ceio.racio_adaptive_alloc = false;
  const Results a = run(kv(26, Scheme::kRacio)), e = run(equal);
  EXPECT_GT(a.goodput_gbps, 1.05 * e.goodput_gbps);
  EXPECT_LT(a.queues[0].distinct_buffers_used, e.queues[0].distinct_buffers_used);
}

TEST(Racio, SurvivesMemoryPressureThatCollapsesCeio) {
  // Throughput: with DRAM near saturation, every cold-buffer DMA forces a writeback that
  // stalls the IIO. Warm, footprint-bounded buffers avoid it; the adaptive budget
  // (adaptive budget) shrinks the footprint as the host's miss counters rise.
  const Results ceio = run(pressured(Scheme::kCeio));
  const Results toasty = run(pressured(Scheme::kToasty));
  const Results w = run(pressured(Scheme::kRacio));
  Scenario fixed = pressured(Scheme::kRacio);
  fixed.ceio.racio_adaptive_budget = false;
  const Results st = run(fixed);
  EXPECT_GT(w.mpps, 3 * ceio.mpps);
  EXPECT_GT(w.mpps, toasty.mpps);
  EXPECT_GT(w.ceio.racio_budget_cuts, 0u);
  EXPECT_LT(w.ceio.racio_budget_min, w.ceio_total_credits / 2);
  EXPECT_GT(w.mpps, st.mpps);                        // the adaptive budget helps...
  EXPECT_LT(w.latency.p999_us, st.latency.p999_us);  // ...and cuts the tail
  EXPECT_EQ(w.drops_nic + w.reordered, 0u);
}

TEST(Racio, BulkFlowsAreCappedAndKeepTheirThroughput) {
  // Adaptive allocation: RDMA flows (identified by transport type) get a small fixed cap and use the
  // slow path beyond it, without losing throughput.
  Scenario s = ceio_mixed_flows(Scheme::kRacio, 2);
  s.warmup = kMillisecond;
  s.measure = 5 * kMillisecond;
  const Results r = run(s);
  double bypass = 0;
  std::uint64_t bypass_slow = 0;
  for (const auto& f : r.flows)
    if (f.id >= 100) {
      bypass += f.goodput_gbps;
      bypass_slow += f.slow_packets;
    }
  EXPECT_GT(bypass, 0.9 * 150);
  EXPECT_GT(bypass_slow, 0u);
  EXPECT_EQ(r.reordered, 0u);
  EXPECT_EQ(r.drops_nic, 0u);
}

TEST(Racio, FlowsSharingAQueueShareItsCreditsAndStayInOrder) {
  // Credits live per receive queue (O(queues) state): several flows on one ring
  // share its credit pool, and each keeps its own arrival order across switches.
  Scenario s = kv(26, Scheme::kRacio);
  for (net::FlowId id = 2; id <= 4; ++id) {
    FlowSetup f = s.flows[0];
    f.spec.id = id;
    f.spec.traffic.rate_gbps = 26.0 / 4;
    s.flows.push_back(f);
  }
  s.flows[0].spec.traffic.rate_gbps = 26.0 / 4;
  const Results r = run(s);
  EXPECT_GT(r.ceio.slow_packets, 0u);  // overloaded: the shared ring runs dry
  EXPECT_EQ(r.reordered, 0u);
  EXPECT_EQ(r.drops_nic, 0u);
  for (const auto& f : r.flows) EXPECT_GT(f.goodput_gbps, 4.0) << "flow " << f.id;
}

TEST(Racio, FlowFasterThanTheSlowPathStaysOnTheFastPath) {
  // A flow faster than one NIC core can drain (150 ns/packet = 6.7 Mpps) must not be
  // pushed to the slow path while its core keeps up: at 80 Gbps of 512 B echo traffic
  // (19.5 Mpps) the baseline delivers everything, and so must RaCIO.
  const Results base = run(echo(80, Scheme::kBaseline)), w = run(echo(80, Scheme::kRacio));
  EXPECT_GT(base.goodput_gbps, 79.0);
  EXPECT_GT(w.goodput_gbps, 0.98 * base.goodput_gbps);
  EXPECT_LT(w.ceio.slow_packets, w.sent_packets / 100);
  EXPECT_EQ(w.reordered + w.drops_nic, 0u);
}

/// One echo queue shared by a steady flow and a flow sending 4096-packet line-rate bursts.
Scenario burst_on_shared_queue(double steady_gbps, bool dctcp) {
  Scenario s = echo(steady_gbps, Scheme::kRacio);
  s.dctcp.enabled = dctcp;
  s.measure = 4 * kMillisecond;
  FlowSetup b = s.flows[0];
  b.spec.id = 2;
  b.spec.traffic.pattern = net::TrafficSpec::Pattern::kMicroburst;
  b.spec.traffic.burst_packets = 4096;
  b.spec.traffic.burst_period = kMillisecond;
  s.flows.push_back(b);
  return s;
}

TEST(Racio, FastFlowReturnsToTheFastPathAfterBurstsOnItsQueue) {
  // A burst on the shared ring pushes a 50 Gbps flow (12.2 Mpps, above the slow path's
  // 6.7 Mpps) to the slow path. With congestion control its sender backs off until the
  // backlog drains, and the flow returns, in order and without loss.
  const Results r = run(burst_on_shared_queue(50, true));
  EXPECT_GT(r.ceio.to_slow, 0u);
  EXPECT_GT(r.ceio.to_fast, 1u);
  double steady = 0;
  for (const auto& f : r.flows)
    if (f.id == 1) steady = f.goodput_gbps;
  EXPECT_GT(steady, 25.0);  // trapped on the slow path it stays near 15
  EXPECT_EQ(r.reordered + r.drops_nic, 0u);
}

TEST(Racio, ABurstingFlowDoesNotPushItsQueueMatesToTheSlowPath) {
  // Only the flow whose packet would be dropped moves to the slow path; light flows that
  // share its queue keep their place and stay on the fast path.
  Scenario s = burst_on_shared_queue(2, false);
  for (net::FlowId id = 3; id <= 4; ++id) {
    FlowSetup f = s.flows[0];
    f.spec.id = id;
    s.flows.push_back(f);
  }
  const Results r = run(s);
  EXPECT_GT(r.ceio.slow_packets, 0u);  // the bursts do use the slow path
  for (const auto& f : r.flows) {
    if (f.id == 2) continue;
    EXPECT_EQ(f.slow_packets, 0u) << "flow " << f.id;
  }
  EXPECT_EQ(r.reordered + r.drops_nic, 0u);
}

TEST(Racio, FlowChurnDoesNotPushFlowsToTheSlowPath) {
  // Flow churn ([CEIO] Fig. 12): hundreds of flows, a new random set of 16 active every
  // 100 us. CEIO's per-flow credits either sit with idle flows (1 s timer) or wait
  // for round-robin re-activation (timer = slot), so traffic moves to the slow
  // path; RaCIO's per-queue credits do not depend on which flows are active.
  ChurnWorkload w;
  w.n_flows = 512;
  w.duration = 2 * kMillisecond;
  Scenario ceio_paper = ceio_flow_churn(Scheme::kCeio, w);
  Scenario ceio_tuned = ceio_flow_churn(Scheme::kCeio, w);
  ceio_tuned.ceio.idle_timeout = w.slot;
  const Results paper = run(ceio_paper), tuned = run(ceio_tuned);
  const Results cw = run(ceio_flow_churn(Scheme::kRacio, w));
  EXPECT_GT(tuned.ceio.slow_packets, tuned.sent_packets / 2);  // RR re-activation lags
  EXPECT_GT(tuned.ceio.deactivations, 100u);
  EXPECT_EQ(cw.ceio.slow_packets, 0u);
  EXPECT_LT(cw.latency.p99_us, tuned.latency.p99_us);
  EXPECT_LE(cw.latency.p99_us, paper.latency.p99_us);
  EXPECT_NEAR(cw.goodput_gbps, 60.0, 1.0);
  EXPECT_EQ(cw.reordered + cw.drops_nic, 0u);
}

}  // namespace ceio::exp
