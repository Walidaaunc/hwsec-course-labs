import json
import numpy as np
from collections import defaultdict

with open ("question_2_4_traces.out", "r") as f:
    # Loads contents from file as JSON data
    data = json.load(f)

    # Cleans the labels
    labels = np.array([
        label.replace("https://www.", "")
        .replace(".com", "")
        .capitalize()
        for label in data["labels"]
    ])

    # Converts 2D array into Numpy for data processing
    traces = np.array(data["traces"])

    # Aggregate statistics (i.e., All Traces Combined)
    print(f"Aggregate")
    print(f"Mean: {np.mean(traces)}")
    print(f"Median: {np.median(traces)}")
    print(f"Min: {np.min(traces)}")
    print(f"Max: {np.max(traces)}")

    aggregate_quantiles = np.quantile(traces, [0.25, 0.5, 0.75])
    print(
        f"Quantiles: "
        f"25% = {aggregate_quantiles[0]}, "
        f"50% = {aggregate_quantiles[1]}, "
        f"75% = {aggregate_quantiles[2]}"
    )

    print(f"Variance: {np.var(traces)}")
    print(f"Standard deviation: {np.std(traces)}")

    # Per-website Statistics
    traces_by_label = defaultdict(list)

    for trace, label in zip(traces, labels):
        traces_by_label[label].append(trace)

    for label, site_traces in traces_by_label.items():
        site_quantiles = np.quantile(site_traces, [0.25, 0.5, 0.75])

        print(f"\nWebsite: {label}")
        print(f"Mean: {np.mean(site_traces)}")
        print(f"Median: {np.median(site_traces)}")
        print(f"Min: {np.min(site_traces)}")
        print(f"Max: {np.max(site_traces)}")

        print(
            f"Quantiles: "
            f"25% = {site_quantiles[0]}, "
            f"50% = {site_quantiles[1]}, "
            f"75% = {site_quantiles[2]}"
        )

        print(f"Variance: {np.var(site_traces)}")
        print(f"Standard deviation: {np.std(site_traces)}")