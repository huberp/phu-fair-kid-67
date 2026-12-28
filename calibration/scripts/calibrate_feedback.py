#!/usr/bin/env python3
"""Generate the offline feedback-model config, fit, or measure all five curves."""

import argparse
from bisect import bisect_right
import csv
import json
import math
from pathlib import Path
import re
import statistics
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
BUNDLE = ROOT / "calibration/feedback.json"
HEADER = ROOT / "src/DSP/Models/Fairchild/FeedbackCalibration.h"
FIELDS = (
    "asymptoteDbm", "dcShiftDb", "acShiftDb", "dcCurvatureDb", "kneeWidthDb",
    "kneeExponent", "acKneeInteraction", "driveVolts", "acDriveInteraction",
    "maxCvVolts", "highpassHz", "lowpassHz", "releaseCvScale",
)
POSITIONS = ((0, 0), (0.15, 1), (1, 0.5), (1, 0.85), (1, 0.15))
FIT_BOUNDS = ((10, 16), (10, 25), (0, 25), (-8, 8), (1, 30), (0.5, 6),
              (-3, 2), (1, 5), (-3, 3))
FIT_SEEDS = (
    (12.5, 14, 16, 0, 19, 2, -0.65, 2.4, -0.1),
    (11.5, 10.1, 14.5, 2, 25, 2.7, 0.8, 3.9, -0.85),
)


def read_bundle():
    bundle = json.loads(BUNDLE.read_text(encoding="utf-8"))
    if bundle["version"] != 1 or bundle["status"] != "provisional":
        raise ValueError("unsupported feedback calibration schema or status")
    if tuple(map(tuple, bundle["presets"])) != POSITIONS:
        raise ValueError("feedback calibration fixtures require the draft spec's knob positions")
    if set(bundle["parameters"]) != set(FIELDS) or not all(
        math.isfinite(bundle["parameters"][key]) for key in FIELDS
    ):
        raise ValueError("invalid feedback calibration parameters")
    return bundle


# implements: D-FAIRKID-11
def generate_header(bundle):
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    revision = re.search(r"set\(PHU_AUDIO_LIB_REVISION ([0-9a-f]{40})\)", cmake)
    if not revision:
        raise ValueError("missing pinned phu-audio-lib revision")
    presets = "".join(f"    {{{a}, {d}}},\n" for a, d in bundle["presets"])
    params = "".join(f"    .{key} = {bundle['parameters'][key]},\n" for key in FIELDS)
    return (
        "#pragma once\n\n"
        "// Generated from calibration/feedback.json by calibrate_feedback.py.\n"
        f"// Bundle v{bundle['version']} ({bundle['status']}); phu-audio-lib {revision[1]}.\n\n"
        '#include "FairchildFeedbackPath.h"\n\n'
        "#include <array>\n\n"
        "namespace Models {\n\n"
        "inline constexpr std::array<ThresholdPositions, 5> feedbackPresets{{\n"
        f"{presets}}}}};\n\n"
        f"inline constexpr FeedbackParameters feedbackCalibration{{\n{params}}};\n\n"
        "} // namespace Models\n"
    )


def read_curves():
    curves = []
    for curve in range(1, 6):
        path = ROOT / f"calibration/reference/Transfere-Curve-{curve}.csv"
        points = []
        with path.open(encoding="utf-8-sig", newline="") as stream:
            for row in csv.reader(stream, delimiter=";"):
                if not row or (row == ["Curve 4"] and curve == 4):
                    continue
                if len(row) != 2:
                    raise ValueError(f"{path.name}: expected input and output levels")
                pair = tuple(float(value.replace(",", ".")) for value in row)
                if not all(map(math.isfinite, pair)):
                    raise ValueError(f"{path.name}: non-finite level")
                points.append(pair)
        points = sorted(set(points))
        if len(points) < 2 or any(a[0] == b[0] for a, b in zip(points, points[1:])):
            raise ValueError(f"{path.name}: insufficient or conflicting input levels")
        curves.append(points)
    return curves


def run_probe(tool, command, data=None):
    result = subprocess.run([str(tool.resolve()), command], input=data, text=True,
                            stdout=subprocess.PIPE, check=True)
    return result.stdout


def below_threshold_penalty(inputs, gr):
    for i in range(1, len(gr)):
        if gr[i - 1] < 3 <= gr[i]:
            crossing = (3 - gr[i - 1]) / (gr[i] - gr[i - 1])
            threshold = inputs[i - 1] + crossing * (inputs[i] - inputs[i - 1])
            probe = threshold - 10
            if probe < inputs[0]:
                return 0.0
            slot = bisect_right(inputs, probe) - 1
            fraction = (probe - inputs[slot]) / (inputs[slot + 1] - inputs[slot])
            at_probe = gr[slot] + fraction * (gr[slot + 1] - gr[slot])
            # Leave margin for the difference between the grid and sample loop.
            return 30 * max(0.0, at_probe - 0.35) ** 2
    return 0.0


# implements: D-FAIRKID-12
def fit(tool, curves, bundle):
    grid = {}
    for row in csv.DictReader(run_probe(tool, "gain-grid").splitlines()):
        key = (int(row["input_dbm"]), int(row["cv_volts"]))
        grid[key] = float(row["output_dbm"])
    if set(grid) != {(x, v) for x in range(-10, 27, 2) for v in range(0, 81, 2)}:
        raise ValueError("incomplete fixed-CV grid")
    if any(not math.isfinite(y) for y in grid.values()):
        raise ValueError("non-finite fixed-CV grid")

    # Pre-interpolate each input's fixed-CV transfer. Only CV varies in the
    # inner root solve. This grid accelerates offline fitting; nothing ships it.
    interpolated = []
    for points in curves[1:]:
        rows = []
        for x, reference in points:
            if not -10 <= x <= 26:
                raise ValueError("reference input outside the fixed-CV grid")
            index = min(24, 2 * math.floor(x / 2))
            fraction = (x - index) / 2
            outputs = tuple(
                grid[index, v] + fraction * (grid[index + 2, v] - grid[index, v])
                for v in range(0, 81, 2)
            )
            rows.append((reference, outputs))
        interpolated.append(([x for x, _ in points], rows))

    ceiling = bundle["parameters"]["maxCvVolts"]
    if not 0 < ceiling <= 80:
        raise ValueError("CV ceiling must be inside the fixed-CV grid")

    def loss(vector):
        if any(not low <= v <= high for v, (low, high) in zip(vector, FIT_BOUNDS)):
            return math.inf
        base, dc_shift, ac_shift, bend, width, exponent, interaction, log_drive, drive_ac = vector
        total = 0.0
        for (ac, dc), (inputs, rows) in zip(bundle["presets"][1:], interpolated):
            backoff = 1 - ac
            asymptote = base - dc_shift * dc + ac_shift * backoff + bend * dc * (1 - dc)
            onset = 10 ** (-(0.5 + width * dc ** exponent * math.exp(interaction * backoff)) / 20)
            drive = math.exp(log_drive + drive_ac * backoff)
            squared = 0.0
            gr = []
            for reference, outputs in rows:
                low, high = 0.0, ceiling
                for _ in range(15):
                    cv = (low + high) / 2
                    slot = int(cv / 2)
                    fraction = cv / 2 - slot
                    output = outputs[slot] + fraction * (outputs[slot + 1] - outputs[slot])
                    magnitude = 10 ** ((output - asymptote) / 20)
                    # Comparing products avoids a singularity at the asymptote.
                    if drive * max(0.0, magnitude - onset) > cv * (1 - magnitude):
                        low = cv
                    else:
                        high = cv
                squared += (output - reference) ** 2
                gr.append(outputs[0] - output)
            total += squared / len(rows) + below_threshold_penalty(inputs, gr)
        return total

    cost, parameters = min(minimize(loss, seed) for seed in FIT_SEEDS)
    if not math.isfinite(cost):
        raise ValueError("no finite feedback fit")
    fitted = list(parameters)
    fitted[7] = math.exp(fitted[7])
    result = dict(bundle)
    result["parameters"] = dict(bundle["parameters"])
    result["parameters"].update(zip(FIELDS, (round(v, 6) for v in fitted)))
    return result


def minimize(loss, seed):
    """Deterministic Nelder–Mead with a fixed start and evaluation budget."""
    dimensions = len(seed)
    simplex = [(loss(seed), seed)]
    for j, (low, high) in enumerate(FIT_BOUNDS):
        point = list(seed)
        point[j] += 0.025 * (high - low)
        simplex.append((loss(point), tuple(point)))
    for _ in range(600):
        simplex.sort()
        best = simplex[0]
        worst_cost, worst = simplex[-1]
        center = [sum(vec[j] for _, vec in simplex[:-1]) / dimensions
                  for j in range(dimensions)]

        def trial(scale):
            point = tuple(c + scale * (c - v) for c, v in zip(center, worst))
            return loss(point), point

        reflected = trial(1.0)
        if reflected[0] < best[0]:
            simplex[-1] = min(reflected, trial(2.0))
        elif reflected[0] < simplex[-2][0]:
            simplex[-1] = reflected
        else:
            contracted = trial(0.5 if reflected[0] < worst_cost else -0.5)
            if contracted[0] < min(worst_cost, reflected[0]):
                simplex[-1] = contracted
            else:
                for i in range(1, len(simplex)):
                    point = tuple((a + b) / 2 for a, b in zip(best[1], simplex[i][1]))
                    simplex[i] = loss(point), point
    return min(simplex)


# tests: REQ-CALIBRATION-4, REQ-CALIBRATION-5, D-FAIRKID-12
def verify(tool, curves):
    points = [(i, x, y) for i, curve in enumerate(curves, 1) for x, y in curve]
    request = "".join(f"{i} {x:.17g}\n" for i, x, _ in points)
    records = list(csv.DictReader(run_probe(tool, "curves", request).splitlines()))
    if len(records) != len(points):
        raise ValueError("feedback probe did not measure every reference point")
    errors = [[] for _ in curves]
    for (curve, x, expected), row in zip(points, records):
        if int(row["curve"]) != curve or not math.isclose(float(row["input_dbm"]), x,
                                                         abs_tol=1e-8):
            raise ValueError("feedback probe returned the wrong input point")
        output = float(row["output_dbm"])
        if not math.isfinite(output):
            raise ValueError("feedback probe returned a non-finite output level")
        errors[curve - 1].append(output - expected)
    passes = True
    print("curve,points,rms_error_db,max_error_db")
    for i, history in enumerate(errors, 1):
        rms = math.sqrt(statistics.mean(e * e for e in history))
        maximum = max(map(abs, history))
        print(f"{i},{len(history)},{rms:.4f},{maximum:.4f}")
        passes &= rms <= 1.0 and maximum <= 2.0
    if not passes:
        print("One or more curves exceed the draft calibration bounds.", file=sys.stderr)
    return 0 if passes else 2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("generate", "check", "fit", "verify"))
    parser.add_argument("--tool", type=Path, help="path to phu_calibrate_feedback")
    parser.add_argument("--forward-tests", type=Path, help="path to phu_forward_audio_path_tests")
    args = parser.parse_args()
    try:
        if args.mode in {"fit", "verify"}:
            if args.tool is None:
                parser.error(f"{args.mode} requires --tool")
            if args.mode == "verify":
                return verify(args.tool, read_curves())
            if args.forward_tests is None:
                parser.error("fit requires --forward-tests to verify the forward-path targets first")
            subprocess.run([str(args.forward_tests.resolve()), "[forward-path]"],
                           check=True, stdout=sys.stderr)
            print(json.dumps(fit(args.tool, read_curves(), read_bundle()), indent=2))
            return 0
        header = generate_header(read_bundle())
        if args.mode == "check":
            if HEADER.read_text(encoding="utf-8") != header:
                raise ValueError("feedback header is stale; run generate")
        else:
            HEADER.write_text(header, encoding="utf-8")
    except (ValueError, KeyError, OSError, subprocess.CalledProcessError) as error:
        print(f"calibrate_feedback: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
