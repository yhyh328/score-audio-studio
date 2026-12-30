#!/usr/bin/env python3
"""Analyze 16-bit PCM WAVs and optionally chart the resulting metrics.

Text analysis uses only the Python standard library. Chart output requires
matplotlib. Values are measured from the selected channel (default: left).
A large jump or rail sample is a candidate artifact, not proof of an audible
click or clipping by itself.
"""

from __future__ import annotations

import argparse
from array import array
from collections import defaultdict
from glob import glob
from hashlib import sha256
from math import sqrt
from pathlib import Path
import sys
import wave


def collect_paths(names: list[str]) -> list[Path]:
    paths: list[Path] = []
    for name in names:
        matches = sorted(Path(p) for p in glob(name))
        if not matches:
            matches = [Path(name)]
        for path in matches:
            if path.is_dir():
                paths.extend(sorted(path.glob("*.wav")))
            elif path.is_file():
                paths.append(path)
            else:
                raise FileNotFoundError(f"No such file or directory: {path}")
    return list(dict.fromkeys(paths))  # Remove duplicates, preserve order.


def analyze(path: Path, interval: float, channel: int) -> dict:
    with wave.open(str(path), "rb") as wav:
        rate = wav.getframerate()
        channels = wav.getnchannels()
        if wav.getcomptype() != "NONE" or wav.getsampwidth() != 2:
            raise ValueError(
                f"{path}: only uncompressed 16-bit PCM WAV is supported"
            )
        if not 0 <= channel < channels:
            raise ValueError(
                f"{path}: channel must be between 0 and {channels - 1}"
            )
        frames = wav.getnframes()
        raw = wav.readframes(frames)

    samples = array("h")
    samples.frombytes(raw)
    if sys.byteorder != "little":
        samples.byteswap()
    if len(samples) != frames * channels:
        raise ValueError(f"{path}: inconsistent PCM data length")

    signal = samples[channel::channels]
    if not signal:
        raise ValueError(f"{path}: empty WAV")

    # These divisions report ratios to PCM full scale. They do not modify audio.
    norm = 32767.0
    peak = max(abs(x) for x in signal) / norm
    rms = sqrt(sum(x * x for x in signal) / len(signal)) / norm
    tail_count = min(len(signal), max(1, round(0.1 * rate)))
    tail = signal[-tail_count:]
    tail_rms = sqrt(sum(x * x for x in tail) / len(tail)) / norm

    # Saturation candidates at or near the two 16-bit integer rails.
    rail_count = sum(x >= 32766 or x <= -32766 for x in signal)

    global_jump = 0
    global_jump_frame = 0
    for frame in range(1, len(signal)):
        jump = abs(signal[frame] - signal[frame - 1])
        if jump > global_jump:
            global_jump = jump
            global_jump_frame = frame

    # Note-event boundaries for a regular score: 0.5, 1.0, 1.5 ... seconds.
    boundary_jump = 0
    boundary_at = None
    k = 1
    while (frame := round(k * interval * rate)) < len(signal):
        if frame > 0:
            jump = abs(signal[frame] - signal[frame - 1])
            if jump > boundary_jump:
                boundary_jump = jump
                boundary_at = frame / rate
        k += 1

    stereo_same = None
    if channels == 2:
        stereo_same = all(
            samples[i] == samples[i + 1]
            for i in range(0, len(samples), 2)
        )

    return {
        "file": path.name,
        "seconds": frames / rate,
        "rate": rate,
        "peak": peak,
        "rms": rms,
        "tail_rms": tail_rms,
        "rail_count": rail_count,
        "rail_pct": 100 * rail_count / len(signal),
        "boundary_jump": boundary_jump / norm,
        "boundary_at": boundary_at,
        "global_jump": global_jump / norm,
        "global_at": global_jump_frame / rate,
        "stereo_same": stereo_same,
        "sha256": sha256(path.read_bytes()).hexdigest(),
    }


def save_analysis_chart(
    rows: list[dict],
    x_labels: list[str],
    output_path: Path,
    title: str,
    x_label: str,
) -> None:
    try:
        import matplotlib.pyplot as plt
    except ImportError as exc:
        raise RuntimeError(
            "chart output requires matplotlib; install tools/requirements.txt"
        ) from exc

    positions = list(range(len(rows)))
    fig, axes = plt.subplots(
        2,
        2,
        figsize=(12, 8),
        constrained_layout=True,
    )

    boundary_ax = axes[0][0]
    boundary_ax.plot(
        positions,
        [row["boundary_jump"] for row in rows],
        marker="o",
        label="Boundary max delta",
    )
    boundary_ax.set_title("Note-boundary discontinuity")
    boundary_ax.set_ylabel("Ratio to PCM full scale")
    boundary_ax.grid(alpha=0.3)
    boundary_ax.legend()

    global_ax = axes[0][1]
    global_ax.plot(
        positions,
        [row["global_jump"] for row in rows],
        marker="o",
        color="tab:red",
        label="Global max delta",
    )
    global_ax.set_title("Largest adjacent-sample jump")
    global_ax.set_ylabel("Ratio to PCM full scale")
    global_ax.grid(alpha=0.3)
    global_ax.legend()

    level_ax = axes[1][0]
    level_ax.plot(
        positions,
        [row["peak"] for row in rows],
        marker="o",
        label="Peak",
    )
    level_ax.plot(
        positions,
        [row["rms"] for row in rows],
        marker="o",
        label="RMS",
    )
    level_ax.plot(
        positions,
        [row["tail_rms"] for row in rows],
        marker="o",
        label="Tail RMS (100 ms)",
    )
    level_ax.set_title("Signal level")
    level_ax.set_ylabel("Ratio to PCM full scale")
    level_ax.grid(alpha=0.3)
    level_ax.legend()

    rail_ax = axes[1][1]
    rail_ax.bar(
        positions,
        [row["rail_pct"] for row in rows],
        color="tab:orange",
    )
    rail_ax.set_title("Samples near PCM rails")
    rail_ax.set_ylabel("Selected-channel samples (%)")
    rail_ax.grid(axis="y", alpha=0.3)

    for axis in axes.flat:
        axis.set_xticks(positions)
        axis.set_xticklabels(x_labels)
        axis.set_xlabel(x_label)

    fig.suptitle(title)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output_path, dpi=150)
    plt.close(fig)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "wavs",
        nargs="+",
        help="WAV files, glob patterns, or directories",
    )
    parser.add_argument(
        "--interval",
        type=float,
        default=0.5,
        help="note-event interval in seconds (default: 0.5)",
    )
    parser.add_argument(
        "--channel",
        type=int,
        default=0,
        help="PCM channel index (default: 0)",
    )
    parser.add_argument(
        "--voices",
        help="comma-separated voice counts matching input files, e.g. 4,8,12,16",
    )
    parser.add_argument(
        "--save",
        type=Path,
        help="also save the Markdown report to this file",
    )
    parser.add_argument(
        "--chart",
        type=Path,
        help="save a comparison chart to this PNG file",
    )
    parser.add_argument(
        "--chart-title",
        default="PCM analysis",
        help="title displayed above the chart (default: PCM analysis)",
    )
    parser.add_argument(
        "--labels",
        help="comma-separated labels matching input files, e.g. SUM,CoeffRMS,SignalRMS",
    )
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.interval <= 0:
        parser.error("--interval must be positive")

    files = collect_paths(args.wavs)
    if not files:
        parser.error("no WAV files found")

    if args.voices and args.labels:
        parser.error("--voices and --labels cannot be used together")

    if args.labels:
        voices = [value.strip() for value in args.labels.split(",")]
        if len(voices) != len(files):
            parser.error("--labels count must match the number of files")
        x_labels = voices
        x_label = "Normalization mode"

    elif args.voices:
        voices = [value.strip() for value in args.voices.split(",")]
        if len(voices) != len(files):
            parser.error("--voices count must match the number of files")
        x_labels = voices
        x_label = "Number of voices"

    else:
        voices = ["-"] * len(files)
        x_labels = [path.stem for path in files]
        x_label = "Input file"

    rows = [analyze(path, args.interval, args.channel) for path in files]

    if args.chart:
        save_analysis_chart(
            rows=rows,
            x_labels=x_labels,
            output_path=args.chart,
            title=args.chart_title,
            x_label=x_label,
        )
        print(f"Saved chart: {args.chart}", file=sys.stderr)

    lines = [
        f"PCM analysis (channel {args.channel}, event interval {args.interval:g}s)",
        "",
        f"| {'Mode' if args.labels else 'Voices'} | File | Duration | Peak | RMS | Boundary max delta | Global max delta | Rail samples | Tail RMS (100ms) |",
        "|---:|---|---:|---:|---:|---:|---:|---:|---:|",
    ]
    # Match the normalization table and keep the historical voice report unchanged.
    level_digits = 5 if args.labels else 4
    for voice, row in zip(voices, rows):
        lines.append(
            f"| {voice} | `{row['file']}` | {row['seconds']:.3f}s | "
            f"{row['peak']:.{level_digits}f} | {row['rms']:.{level_digits}f} | "
            f"{row['boundary_jump']:.4f} | {row['global_jump']:.4f} | "
            f"{row['rail_count']} ({row['rail_pct']:.3f}%) | "
            f"{row['tail_rms']:.4f} |"
        )

    groups = defaultdict(list)
    for row in rows:
        groups[row["sha256"]].append(row["file"])
    duplicates = [names for names in groups.values() if len(names) > 1]

    lines.append("")
    if duplicates:
        lines.append("Identical WAV files (byte-for-byte SHA-256):")
        lines.extend(
            "- " + ", ".join(f"`{name}`" for name in names)
            for names in duplicates
        )
    else:
        lines.append("No byte-for-byte identical WAV files in this set.")

    lines += [
        "",
        "Notes: Boundary max delta is |sample[n] - sample[n-1]| at interval "
        "boundaries; a large value does not alone prove an audible click.",
        "Rail samples count values >=32766 or <=-32766 (selected channel only); "
        "these are saturation candidates, not definitive proof of clipping.",
        "Tail RMS indicates whether there is substantial signal near the end "
        "but does not alone prove the WAV was truncated.",
    ]

    report = "\n".join(lines)
    print(report)
    if args.save:
        args.save.parent.mkdir(parents=True, exist_ok=True)
        args.save.write_text(report + "\n", encoding="utf-8")

    return 0

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (FileNotFoundError, RuntimeError, ValueError, wave.Error) as exc:
        raise SystemExit(f"Error: {exc}") from exc
