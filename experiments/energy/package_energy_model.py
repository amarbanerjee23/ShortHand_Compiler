"""Estimate CPU-package J/inference from independently reviewed reference runs."""
import math
import statistics

SCHEMA = 'shorthand.package_energy_calibration.v1'
BOUNDARY = 'fresh_process_cpu_package_gross'
MAX_LOG_ERROR = math.log(1.20)


def positive(value):
    if type(value) not in (int, float) or not math.isfinite(value) or value <= 0:
        raise ValueError('expected a positive finite observation')
    return value


def features(row):
    elapsed = positive(row['elapsed_seconds'])
    if elapsed < 1:
        raise ValueError('energy observations require at least one second')
    cpu = row['cpu_seconds']
    if type(cpu) not in (float, int) or not math.isfinite(cpu) or not 0 <= cpu <= elapsed + 0.02:
        raise ValueError('invalid CPU time for a single pinned CPU')
    count = row['predictions']
    if type(count) is not int or count <= 0:
        raise ValueError('invalid prediction count')
    return elapsed, min(1.0, cpu / elapsed), count


def observed(row):
    if row['output_parity'] is not True:
        raise ValueError('reference output parity is required')
    elapsed, utilization, _ = features(row)
    return utilization, math.log(positive(row['package_joules']) / elapsed)


def fit(reference, context):
    if (reference['schema'] != SCHEMA or reference['boundary'] != BOUNDARY
            or not context or reference['context'] != context):
        raise ValueError('incompatible energy calibration context or boundary')
    if reference['source'] != 'hardware_reported_cpu_package' or not reference['provenance'].strip():
        raise ValueError('hardware-reported package reference provenance required')
    uncertainty = positive(reference['reference_relative_uncertainty'])
    if uncertainty >= 1:
        raise ValueError('invalid reference uncertainty')
    training, validation = reference['training'], reference['validation_pairs']
    test_rows = [pair[side] for pair in validation for side in ('shorthand', 'baseline')]
    for key in ('session', 'family'):
        train_groups = {row[key] for row in training}
        test_groups = {row[key] for row in test_rows}
        if (len(train_groups) < 3 or len(test_groups) < 3 or train_groups & test_groups
                or any(not isinstance(group, str) or not group.strip()
                       for group in train_groups | test_groups)):
            raise ValueError(f'calibration requires distinct training and validation {key} groups')
    if len(training) < 12 or len(validation) < 12:
        raise ValueError('insufficient calibration observations')
    capture_ids = [row['capture_id'] for row in [*training, *test_rows]]
    if len(set(capture_ids)) != len(capture_ids) or not all(capture_ids):
        raise ValueError('duplicate or missing reference capture IDs')

    points = [observed(row) for row in training]
    xs, ys = zip(*points)
    x_mean, y_mean = statistics.mean(xs), statistics.mean(ys)
    variance = sum((x - x_mean) ** 2 for x in xs)
    if max(xs) - min(xs) < 0.10:
        raise ValueError('insufficient CPU utilization coverage')
    slope = max(0, sum((x - x_mean) * (y - y_mean) for x, y in points) / variance)
    intercept = y_mean - slope * x_mean
    durations = [row['elapsed_seconds'] for row in training]
    bounds = (min(xs), max(xs), min(durations), max(durations))
    model = {'intercept': intercept, 'slope': slope, 'bounds': bounds}

    absolute_errors, ratio_errors = [], []
    for pair in validation:
        left, right = pair['shorthand'], pair['baseline']
        if any(left[key] != right[key] for key in ('session', 'family', 'predictions')):
            raise ValueError('reference observations must be paired within the same workload and session')
        errors = []
        for row in (left, right):
            observed(row)
            _, _, count = features(row)
            errors.append(math.log(predict(model, row) / (row['package_joules'] / count)))
        absolute_errors.extend(map(abs, errors))
        ratio_errors.append(abs(errors[0] - errors[1]))
    if max(absolute_errors + ratio_errors) > MAX_LOG_ERROR:
        raise ValueError('calibration exceeds held-out absolute or paired-ratio error limit')
    return model | {
        'absolute_error': max(absolute_errors) - math.log1p(-uncertainty),
        'ratio_error': max(ratio_errors) + math.log1p(uncertainty) - math.log1p(-uncertainty),
        'held_out_pairs': len(validation),
        'held_out_absolute_log_error': max(absolute_errors),
        'held_out_ratio_log_error': max(ratio_errors),
    }


def predict(model, row):
    elapsed, utilization, count = features(row)
    x_min, x_max, time_min, time_max = model['bounds']
    if not x_min <= utilization <= x_max or not time_min <= elapsed <= time_max:
        raise ValueError('observation outside calibration feature range')
    return math.exp(model['intercept'] + model['slope'] * utilization) * elapsed / count


def estimate(model, pairs, baseline):
    left, right = [], []
    for pair in pairs:
        if pair['shorthand']['predictions'] != pair[baseline]['predictions']:
            raise ValueError('inference counts differ')
        left.append(predict(model, pair['shorthand']))
        right.append(predict(model, pair[baseline]))
    # Use the entire range of observed paired ratios plus the worst held-out
    # log-ratio residual and reference uncertainty. This is an empirical envelope.
    ratios = [a / b for a, b in zip(left, right)]
    factor = math.exp(model['ratio_error'])
    lower, upper = min(ratios) / factor, max(ratios) * factor
    absolute_factor = math.exp(model['absolute_error'])
    return {
        'status': 'estimated',
        'boundary': BOUNDARY,
        'shorthand_estimated_joules_per_inference': statistics.mean(left),
        'baseline_estimated_joules_per_inference': statistics.mean(right),
        'shorthand_empirical_range': [min(left) / absolute_factor, max(left) * absolute_factor],
        'baseline_empirical_range': [min(right) / absolute_factor, max(right) * absolute_factor],
        'paired_empirical_energy_ratio_range': [lower, upper],
        'estimated_savings_supported': upper < 1,
        'held_out_pairs': model['held_out_pairs'],
        'held_out_absolute_log_error': model['held_out_absolute_log_error'],
        'held_out_ratio_log_error': model['held_out_ratio_log_error'],
    }
