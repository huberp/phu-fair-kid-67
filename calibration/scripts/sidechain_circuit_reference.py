#!/usr/bin/env python3
"""Run the phase-swept +10 dB step through an ngspice sidechain reference.

The circuit detector uses the schematic redraw's passive values. Unknown
amplifier and transformer behaviour is swept or fitted to the same static
operating points as the behavioral model. A behavioral control must reproduce
the C++ overshoot before the circuit rows are meaningful.
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import itertools
import json
import math
from pathlib import Path
from string import Template
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
CIRCUIT = ROOT / "calibration/circuit"
BUNDLE = ROOT / "calibration/feedback.json"
FACTORY = (1.0, 0.5)
GRID_RATE = 192000
CYCLE = GRID_RATE // 1000
PHASES = 32
T_STEP = 0.1
T_FADE = 0.02
CAPTURE = 0.05
STEADY = 0.01
ATTACK_SECONDS = {"P1": 0.0002, "P3": 0.0004}
RELEASE_SECONDS = {"P1": 0.3, "P3": 2.0}


def peak_volts(dbm):
    return 10.0 * 10 ** ((dbm - 19.2) / 20)


def gain_tables(tool, levels):
    probe = subprocess.run([str(tool.resolve()), "gain-grid"], text=True,
                           stdout=subprocess.PIPE, check=True).stdout
    grid = {}
    for row in csv.DictReader(probe.splitlines()):
        grid[int(row["input_dbm"]), int(row["cv_volts"])] = float(row["output_dbm"])
    tables = {}
    for level in levels:
        low = 2 * math.floor(level / 2)
        if (low, 0) not in grid or (low + 2, 0) not in grid:
            raise ValueError(f"{level} dBm is outside the fixed-CV grid")
        fraction = (level - low) / 2
        tables[level] = [
            (cv, 10 ** ((grid[low, cv] + fraction * (grid[low + 2, cv] - grid[low, cv]) - level) / 20))
            for cv in range(0, 81, 2)
        ]
    return tables


def gain_at(table, cv):
    cv = min(max(cv, table[0][0]), table[-1][0])
    for (c0, g0), (c1, g1) in zip(table, table[1:]):
        if cv <= c1:
            return g0 + (g1 - g0) * (cv - c0) / (c1 - c0)
    return table[-1][1]


def cv_for_gr(table, gr):
    target = table[0][1] * 10 ** (-gr / 20)
    for (c0, g0), (c1, g1) in zip(table, table[1:]):
        if g1 <= target <= g0:
            return c0 + (c1 - c0) * (g0 - target) / (g0 - g1)
    raise ValueError(f"{gr} dB GR is outside the fixed-CV grid")


def fundamental(samples):
    re = sum(x * math.cos(2 * math.pi * n / CYCLE) for n, x in enumerate(samples))
    im = sum(x * math.sin(2 * math.pi * n / CYCLE) for n, x in enumerate(samples))
    return 2 * math.hypot(re, im) / len(samples)


class Reference:
    def __init__(self, args, tables):
        self.args = args
        self.tables = tables
        self.start, self.end = args.end_dbm - 10, args.end_dbm
        self.main = Template((CIRCUIT / "sidechain_reference.cir").read_text(encoding="utf-8"))
        self.detectors = {
            name: Template((CIRCUIT / f"detector_{name}.inc").read_text(encoding="utf-8"))
            for name in ("circuit", "control")
        }

    def run(self, model, values, phase, step, cv0, stop, save):
        def pwl(level):
            return ", ".join(f"{cv}, {gain:.9g}" for cv, gain in self.tables[level])

        # step=True: start -> end at T_STEP; None: hold start; False: hold end.
        start_peak = peak_volts(self.start if step or step is None else self.end)
        end_peak = peak_volts(self.start if step is None else self.end)
        change = T_STEP if step else 1.0
        table_switch = T_STEP if step else (1.0 if step is None else 0.0)
        with tempfile.TemporaryDirectory(prefix="phu-sidechain-") as folder:
            output = Path(folder) / "trace.txt"
            netlist = self.main.substitute(
                start_peak=f"{start_peak:.12g}", end_peak=f"{end_peak:.12g}",
                t_fade=f"{T_FADE:.12g}", t_step=f"{change:.12g}", t_table=f"{table_switch:.12g}",
                t_edge=f"{change + 1e-9:.12g}",
                omega=f"{2 * math.pi * 1000:.17g}", phase=f"{phase:.17g}",
                start_table=pwl(self.start), end_table=pwl(self.end),
                detector=self.detectors[model].substitute(values),
                cv0=f"{cv0:.12g}", t_grid=f"{1 / GRID_RATE:.12g}",
                t_stop=f"{stop:.12g}", t_save=f"{save:.12g}", t_max="1e-6",
                output=output,
            )
            path = Path(folder) / "reference.cir"
            path.write_text(netlist, encoding="utf-8")
            result = subprocess.run(["ngspice", "-b", str(path)], text=True,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if result.returncode or not output.exists():
                raise RuntimeError(f"ngspice failed:\n{result.stdout[-2000:]}")
            rows = [line.split() for line in output.read_text().splitlines() if line.strip()]
        out = [float(row[1]) for row in rows]
        cv = [float(row[3]) for row in rows]
        return out, cv

    def steady_gr(self, model, values, level, cv0=0.0):
        stop = T_STEP
        out, cv = self.run(model, values, 0.0, None if level == self.start else False, cv0,
                           stop, stop - STEADY - 1 / GRID_RATE)
        window = out[-int(STEADY * GRID_RATE):]
        gr = 20 * math.log10(peak_volts(level) * self.tables[level][0][1] / fundamental(window))
        return gr, sum(cv[-len(window):]) / len(window)

    def fit_circuit(self, rs, c_timing, vmax):
        """Choose gain and bias so both steady operating points match the targets."""
        targets = (self.args.start_gr, self.args.final_gr)
        levels = (self.start, self.end)
        need = [cv_for_gr(self.tables[level], gr) for level, gr in zip(levels, targets)]
        peaks = [peak_volts(level) * gain_at(self.tables[level], cv)
                 for level, cv in zip(levels, need)]

        def drive(gain, peak):
            x = gain * peak
            return x / (1 + (x / vmax) ** 8) ** 0.125

        def spread(gain):
            return drive(gain, peaks[1]) - drive(gain, peaks[0])

        # Ideal peak detector initial guess. The saturating ceiling makes
        # spread() rise then fall; use the first, sub-ceiling crossing.
        low, high = 0.0, 1e-3
        while spread(high) < need[1] - need[0]:
            low, high = high, high * 1.05
            if high > 1e6 or spread(high) < spread(low):
                return None
        for _ in range(80):
            mid = (low + high) / 2
            low, high = (mid, high) if spread(mid) < need[1] - need[0] else (low, mid)
        gain = (low + high) / 2
        point = [gain, drive(gain, peaks[1]) - need[1]]

        def values_for(x):
            return dict(gain=f"{x[0]:.12g}", vbias=f"{x[1]:.12g}", vmax=vmax,
                        rs=rs, c_timing=f"{c_timing}u")

        def residual(x):
            if x[0] <= 0 or x[1] < 0:
                return None
            return [self.steady_gr("circuit", values_for(x), level)[0] - target
                    for level, target in zip(levels, targets)]

        error = residual(point)
        if error is None:
            return None
        # Finite-difference Jacobian, then Broyden updates on simulated GR.
        steps = (0.01 * point[0], 1.0)
        jacobian = [[0.0, 0.0], [0.0, 0.0]]
        for column, step in enumerate(steps):
            moved = list(point)
            moved[column] += step
            shifted = residual(moved)
            if shifted is None:
                return None
            for row in range(2):
                jacobian[row][column] = (shifted[row] - error[row]) / step
        for _ in range(8):
            if max(map(abs, error)) < 0.05:
                return values_for(point), point[0], point[1]
            (a, b), (c, d) = jacobian
            det = a * d - b * c
            if det == 0:
                return None
            delta = [-(d * error[0] - b * error[1]) / det, -(-c * error[0] + a * error[1]) / det]
            point = [point[0] + delta[0], point[1] + delta[1]]
            updated = residual(point)
            if updated is None:
                return None
            change = [u - e for u, e in zip(updated, error)]
            norm = delta[0] ** 2 + delta[1] ** 2
            for row in range(2):
                predicted = jacobian[row][0] * delta[0] + jacobian[row][1] * delta[1]
                for column in range(2):
                    jacobian[row][column] += (change[row] - predicted) * delta[column] / norm
            error = updated
        return None

    def control_values(self, position):
        bundle = json.loads(BUNDLE.read_text(encoding="utf-8"))["parameters"]
        ac, dc = FACTORY
        backoff = 1 - ac
        asymptote = (bundle["asymptoteDbm"] - bundle["dcShiftDb"] * dc
                     + bundle["acShiftDb"] * backoff + bundle["dcCurvatureDb"] * dc * (1 - dc))
        width = 0.5 + bundle["kneeWidthDb"] * dc ** bundle["kneeExponent"] * math.exp(
            bundle["acKneeInteraction"] * backoff)
        return dict(
            c_hp=f"{1 / (2 * math.pi * bundle['highpassHz'] * 1000):.12g}",
            c_lp=f"{1 / (2 * math.pi * bundle['lowpassHz'] * 1000):.12g}",
            scale=f"{10 ** ((19.2 - asymptote) / 20) / 10:.12g}",
            onset=f"{10 ** (-width / 20):.12g}",
            drive=f"{bundle['driveVolts'] * math.exp(bundle['acDriveInteraction'] * backoff):.12g}",
            max_cv=bundle["maxCvVolts"], attack=ATTACK_SECONDS[position],
            release=RELEASE_SECONDS[position] * bundle["releaseCvScale"],
        )

    # tests: REQ-SIDECHAIN-6, REQ-TIMING-1 (offline circuit reference)
    def step(self, model, values, cv0, pool):
        offsets = [2 * math.pi * p / PHASES for p in range(PHASES)]
        save = T_STEP - 1 / 1000 - 0.5 / GRID_RATE
        runs = list(pool.map(lambda phase: self.run(model, values, phase, True, cv0,
                                                    T_STEP + CAPTURE, save)[0], offsets))
        length = min(map(len, runs))
        runs = [run[:length] for run in runs]
        pre = CYCLE
        ratios = []
        for run in runs:
            after = run[pre:]
            ratios.append(20 * math.log10(max(map(abs, after)) /
                                          max(map(abs, after[-int(STEADY * GRID_RATE):]))))
        worst = max(ratios)
        worst_phase = 360 * ratios.index(worst) / PHASES

        def gr_at(n):
            angle = 2 * math.pi * (n - pre) / CYCLE
            re = sum(run[n] * math.cos(o + angle) for run, o in zip(runs, offsets))
            im = sum(run[n] * math.sin(o + angle) for run, o in zip(runs, offsets))
            level = self.start if n < pre else self.end
            dry = peak_volts(level) * self.tables[level][0][1]
            return 20 * math.log10(dry / (2 * math.hypot(re, im) / PHASES))

        gr = [gr_at(n) for n in range(length)]
        initial = sum(gr[:pre]) / pre
        final = sum(gr[-int(STEADY * GRID_RATE):]) / int(STEADY * GRID_RATE)
        target = initial + (1 - math.exp(-1)) * (final - initial)
        attack = math.nan
        for n in range(pre + 1, length):
            if gr[n - 1] < target <= gr[n]:
                attack = 1000 * (n - pre - 1 + (target - gr[n - 1]) / (gr[n] - gr[n - 1])) / GRID_RATE
                break
        return initial, final, attack, worst, worst_phase, ratios[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tool", type=Path, required=True, help="path to phu_calibrate_feedback")
    parser.add_argument("--end-dbm", type=float, default=14.919128418,
                        help="input level at 10 dB GR; default from docs/feedback-calibration.md")
    parser.add_argument("--start-gr", type=float, default=1.647)
    parser.add_argument("--final-gr", type=float, default=10.0)
    parser.add_argument("--source-ohms", default="25,50,100,200,400")
    parser.add_argument("--timing-uf", default="2,4", help="C113 = 2 uF, C111 = 4 uF")
    parser.add_argument("--ceiling-volts", default="300,600,1000",
                        help="T104 peak ceiling; the static fit needs about 170 V")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()

    reference = Reference(args, gain_tables(args.tool, (args.end_dbm - 10, args.end_dbm)))
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(["model", "position_or_rs_ohm", "c_timing_uf", "vmax_v", "gain", "bias_v",
                     "initial_gr_db", "final_gr_db", "attack_ms", "worst_overshoot_db",
                     "worst_phase_deg", "zero_phase_overshoot_db"])
    # A causal feedback loop cannot change CV before a crest-phase step reaches
    # the output, so that crest carries nearly the whole GR change.
    start_table, end_table = reference.tables[reference.start], reference.tables[reference.end]
    held = gain_at(end_table, cv_for_gr(start_table, args.start_gr))
    settled = gain_at(end_table, cv_for_gr(end_table, args.final_gr))
    writer.writerow(["no-response bound", "", "", "", "", "", f"{args.start_gr:.4f}",
                     f"{args.final_gr:.4f}", "", f"{20 * math.log10(held / settled):.4f}", "", ""])
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for position in ATTACK_SECONDS:
            values = reference.control_values(position)
            result = reference.step("control", values, 0.0, pool)
            writer.writerow(["control", position, "", "", "", "", *(f"{x:.4f}" for x in result)])
            sys.stdout.flush()
        sweep = itertools.product(map(float, args.source_ohms.split(",")),
                                  map(float, args.timing_uf.split(",")),
                                  map(float, args.ceiling_volts.split(",")))
        for rs, c_timing, vmax in sweep:
            fitted = reference.fit_circuit(rs, c_timing, vmax)
            if fitted is None:
                writer.writerow(["circuit", rs, c_timing, vmax, "fit failed", *[""] * 7])
                continue
            values, gain, bias = fitted
            result = reference.step("circuit", values, 0.0, pool)
            writer.writerow(["circuit", rs, c_timing, vmax, f"{gain:.6g}", f"{bias:.4f}",
                             *(f"{x:.4f}" for x in result)])
            sys.stdout.flush()
    return 0


if __name__ == "__main__":
    sys.exit(main())
