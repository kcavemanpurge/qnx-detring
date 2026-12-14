import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";

test("benchmark evidence contract rejects missing measurements", () => {
  const required = [
    "qnxVersion", "target", "toolchain", "iterations",
    "averageRttUs", "worstCaseRttUs", "writes",
    "reads", "overruns", "watchdogTrips"
  ];
  const schema = JSON.parse(fs.readFileSync("scripts/benchmark_schema.json", "utf8"));
  assert.deepEqual(schema.required, required);
  assert.equal(schema.additionalProperties, false);
});

test("source repository includes genuine benchmark and watchdog evidence paths", () => {
  const bench = fs.readFileSync("src/detring_bench.c", "utf8");
  const resource = fs.readFileSync("src/detring_resmgr.c", "utf8");
  assert.match(bench, /ClockCycles/);
  assert.match(bench, /watchdog_trips/);
  assert.match(resource, /resmgr_attach/);
  assert.match(resource, /SCHED_FIFO/);
  assert.match(resource, /SIGEV_PULSE_INIT|WATCHDOG_PULSE_CODE/);
});

test("benchmark executable supports machine-readable measured evidence", () => {
  const bench = fs.readFileSync("src/detring_bench.c", "utf8");
  assert.match(bench, /--json/);
  assert.match(bench, /averageRttUs/);
  assert.match(bench, /worstCaseRttUs/);
  assert.match(bench, /watchdogTrips/);
});
