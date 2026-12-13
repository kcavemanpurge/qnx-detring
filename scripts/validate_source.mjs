import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const checks = [
  ["resource manager", "src/detring_resmgr.c", "resmgr_attach"],
  ["QNX channel", "src/detring_resmgr.c", "dispatch_create_channel"],
  ["real-time scheduler", "src/detring_resmgr.c", "SCHED_FIFO"],
  ["pulse watchdog", "src/detring_resmgr.c", "SIGEV_PULSE_INIT"],
  ["benchmark timing", "src/detring_bench.c", "ClockCycles"],
  ["devctl arm", "src/detring.h", "DCMD_DETRING_ARM_WD"],
  ["fixed ring", "src/detring.h", "DETRING_SLOTS"]
];

let failed = false;
for (const [label, relative, needle] of checks) {
  const text = fs.readFileSync(path.join(root, relative), "utf8");
  if (text.includes(needle)) {
    console.log(`PASS: ${label}`);
  } else {
    console.log(`FAIL: ${label}: missing ${needle}`);
    failed = true;
  }
}

if (failed) process.exit(1);
console.log("Detring source validation passed.");
