"""Compare action, X/Y/Z, health, frame pointers and camera, once per field."""

import csv

for i, name in enumerate(("Guy", "Cody", "Haggar")):
    traces = []
    for board in ("cps", "neo"):
        with open(f"{board}{i}.csv") as f:
            rows = list(csv.reader(f))
        assert len(rows) == 1050 and all(len(row) == 9 for row in rows)
        traces.append(rows)
    original, cart = traces
    matches = [a == b for a, b in zip(original, cart)]
    exact = sum(matches[435:900])
    print(
        f"{name}: {sum(matches)}/1050 frames identical, {exact}/465 for the punch, jump, special and walk sequence"
    )
    assert exact >= 455
