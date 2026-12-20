"""Train a prototype ReLU layer and a ridge readout on the pinned digit split."""
import math
from pathlib import Path

from source_workload import read_split

DATA = Path(__file__).resolve().parents[3] / "tests/ai_application/data"
CLASSES = 10
HIDDEN = 2 * CLASSES
QUALITY_FLOOR = 0.85


def forward(layer, inputs):
    outputs = layer["bias"].copy()
    width = len(outputs)
    for i, x in enumerate(inputs):
        for j in range(width):
            outputs[j] += x * layer["weights"][i*width+j]
    return [max(0.0, x) for x in outputs] if layer["relu"] else outputs


def solve(gram, rhs):
    """Solve the positive definite ridge system for all ten classes together."""
    n = len(gram)
    lower = [[0.0]*n for _ in range(n)]
    for i in range(n):
        for j in range(i+1):
            v = gram[i][j] - sum(lower[i][k]*lower[j][k] for k in range(j))
            lower[i][j] = math.sqrt(v) if i == j else v/lower[j][j]
    for i in range(n):
        for c in range(CLASSES):
            rhs[i][c] = (rhs[i][c]-sum(lower[i][k]*rhs[k][c] for k in range(i)))/lower[i][i]
    for i in reversed(range(n)):
        for c in range(CLASSES):
            rhs[i][c] = (rhs[i][c]-sum(lower[k][i]*rhs[k][c] for k in range(i+1,n)))/lower[i][i]
    return rhs


def train(rows):
    # Split each digit in two by training order. Features are positive
    # similarities to class prototypes with a learned offset per prototype.
    centers = []
    for label in range(CLASSES):
        group = [row for row in rows if row[-1] == label]
        for offset in (0,1):
            fold = group[offset::2]
            centers.append([sum(r[i] for r in fold)/(16*len(fold)) for i in range(64)])
    hidden = dict(weights=[2*c[i] for i in range(64) for c in centers],
                  bias=[-sum(v*v for v in c) for c in centers], relu=True)
    # Fit one ridge readout per class with a separate intercept column.
    n = HIDDEN + 1
    gram = [[float(i == j) for j in range(n)] for i in range(n)]
    rhs = [[0.0]*CLASSES for _ in range(n)]
    for row in rows:
        h = forward(hidden, [x/16 for x in row[:-1]]) + [1.0]
        for i, value in enumerate(h):
            rhs[i][row[-1]] += value
            for j in range(i+1):
                gram[i][j] += value*h[j]
    fit = solve(gram, rhs)
    return [hidden, dict(weights=[v for row in fit[:-1] for v in row], bias=fit[-1], relu=False)]


def fixture():
    layers = train(read_split(DATA / "optdigits.tra.csv"))
    test = read_split(DATA / "optdigits.tes.csv")
    graph = dict(schema="shorthand.veda.dense.v1", rows=len(test), inputs=64,
                 divisor=16, layers=layers)
    predictions = []
    for row in test:
        h = forward(layers[0], [x/16 for x in row[:-1]])
        scores = forward(layers[1], h)
        predictions.append(scores.index(max(scores)))
    correct = sum(p == r[-1] for p,r in zip(predictions,test))
    if correct/len(test) < QUALITY_FLOOR:
        raise ValueError("trained classifier failed held-out quality floor")
    data = "1\n" + "".join(" ".join(map(str,r[:-1]))+"\n" for r in test)
    oracle = "".join(f"{p}\n" for p in predictions) + f"{sum(predictions)}\n"
    return graph, data.encode(), oracle.encode(), dict(correct=correct, total=len(test),
                                                      accuracy=correct/len(test), floor=QUALITY_FLOOR)
