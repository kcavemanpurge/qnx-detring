const reportFile = document.querySelector("#report-file");
const loadReport = document.querySelector("#load-report");
const benchmarkOutput = document.querySelector("#benchmark-output");
const runState = document.querySelector("#run-state");

loadReport.addEventListener("click", () => reportFile.click());

reportFile.addEventListener("change", async () => {
  const file = reportFile.files?.[0];
  if (!file) return;

  try {
    const report = JSON.parse(await file.text());
    const benchmark = report.benchmark ?? report;
    if (report.status === "example-not-measured") {
      throw new Error("This is a template, not measured benchmark evidence.");
    }
    const avg = benchmark.averageRttUs ?? benchmark.avgRttUs;
    const max = benchmark.worstCaseRttUs ?? benchmark.maxRttUs;
    const trips = benchmark.watchdogTrips ?? benchmark.watchdog_trips;

    document.querySelector("#avg-rtt").textContent =
      Number.isFinite(Number(avg)) ? `${Number(avg).toFixed(2)} us` : "—";
    document.querySelector("#max-rtt").textContent =
      Number.isFinite(Number(max)) ? `${Number(max).toFixed(2)} us` : "—";
    document.querySelector("#watchdog-trips").textContent =
      Number.isFinite(Number(trips)) ? String(trips) : "—";
    document.querySelector("#fail-safe-state").textContent =
      Number(trips) > 0 ? "FAIL-SAFE TRIPPED" : "NO TRIP RECORDED";
    runState.textContent = "JSON LOADED";
    benchmarkOutput.textContent =
      JSON.stringify(report, null, 2);
  } catch (error) {
    runState.textContent = "INVALID DATA";
    benchmarkOutput.textContent =
      `Report could not be parsed:\n${error instanceof Error ? error.message : String(error)}\n\nNo values were changed.`;
  }
});
