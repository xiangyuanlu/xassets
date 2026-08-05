#!/usr/bin/env python3

from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
MANAGER = (
    ROOT / "Biz/src/Monitor/MetricManager.cpp"
).read_text(encoding="utf-8")

add_metric = MANAGER.split(
    "int MetricManager::AddMetric", 1
)[1].split(
    "int MetricManager::AddTelemetry", 1
)[0]

assert "ShouldDispatchAfter" in add_metric, (
    "MetricManager must suppress unchanged non-environment metrics before dispatch"
)

with tempfile.TemporaryDirectory(prefix="xassets-metric-policy-") as temp_dir:
    binary = Path(temp_dir) / "test_metric_delivery_policy"
    subprocess.run(
        [
            "g++",
            "-std=c++17",
            "-I",
            str(ROOT / "Biz/include"),
            str(ROOT / "tests/test_metric_delivery_policy.cpp"),
            str(ROOT / "Biz/src/Monitor/Metric.cpp"),
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([str(binary)], check=True)

print("metric delivery policy: PASS")
