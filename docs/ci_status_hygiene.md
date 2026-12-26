# CI status hygiene

ShortHand CI publishes two stable commit-status contexts:

- `ci / ubuntu (push)`
- `ci / ubuntu (pull_request)`

GitHub commit statuses are scoped to a commit SHA rather than a branch name. A newly created feature branch can initially point at the same SHA as the default branch. If that feature-branch run is superseded and cancelled, publishing a failure status from the cancelled run would overwrite the otherwise valid status on the shared SHA.

The CI workflow therefore keeps `cancel-in-progress: true` for efficient superseded-run handling, but the event-specific status publisher is guarded with `always() && !cancelled()`. A cancelled run does not publish a terminal custom status. Genuine completed failures still publish `failure`, and genuine completed successes still publish `success`.

The `scripts/check_ci_status_hygiene.sh` regression guard verifies the concurrency grouping, cancellation policy, target SHA expression, cancellation-safe publisher condition, and stable status context naming.

This policy must remain in place before feature work such as PR70 is resumed so branch creation or rapid follow-up pushes cannot contaminate the default-branch status for a shared commit SHA.

## Scheduling macOS jobs

A source commit can trigger both push and pull-request CI. Each run builds the compiler and the CPU packages on macOS 15 arm64. The four jobs share a [concurrency group](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax#jobsjob_idconcurrency) keyed by the caller workflow and source commit. The PR uses its head SHA for scheduling, while checkout still tests the PR merge revision.

Only one of those jobs requests a macOS runner at a time. `queue: max` keeps the other jobs waiting without replacing earlier pending jobs. Each job still runs independently and must pass. Unrelated commits and release workflows have separate groups. This limits simultaneous demand but cannot guarantee that GitHub will assign a runner.

## Retrying a hosted runner assignment failure

In PR #148 and its merge, GitHub could not assign macOS runners. Those jobs ended as cancelled before any step ran. The final `ubuntu` job correctly reported the missing results as a failure.

[The retry workflow](../.github/workflows/retry-ci.yml) on the default branch listens for completed `ci` runs on same-repository pushes and pull requests. [The retry script](../scripts/retry_ci.py) checks the entire failed attempt. A job qualifies only when it has no runner, no steps and GitHub's check annotation says a hosted runner could not acquire the job. Capacity notices and generic server errors alone are insufficient.

The only other allowed failures are the final dependency check with successful status publication and the expected skips for candidate bundles and build release. A failed test, timeout, unexpected skip, started job cancellation or cancelled workflow stops recovery. Forks are excluded. The retry workflow reads its code from the default branch and never loads PR artifacts.

The first retry waits 60 seconds and the second waits 120 seconds. Manual attempts count toward the three-attempt limit. After the delay, the script checks the run, attempt and current branch or open PR head again. It asks GitHub to rerun failed jobs and their dependents on the same run. The original CI workflow still owns both status contexts and the release gate.

If no retry is requested, inspect the retry step log, the original job annotations and the attempt number. A missing diagnostic, incomplete response, API error or exhausted retry budget leaves the original failure visible. Resolve any real failure before manually rerunning CI.

## Ubuntu dependency setup

The [Ubuntu package installer](../scripts/install_ci_ubuntu_packages.sh) handles stalled package indexes inside the running job. It reads only the runner's Ubuntu sources. Each index refresh has a 180-second limit with 15 seconds for termination. APT uses 15-second HTTP and HTTPS timeouts and one transport retry. Partial index updates count as failures.

After an APT error or timeout, the installer tries the index refresh once more. On amd64 it substitutes Ubuntu's HTTPS archive for the hosted mirror list or Azure archive in a temporary source file, preserving suites, components and signing keys. ARM64 keeps Ubuntu Ports. If both attempts fail, the job fails before installation. Installation runs once using the successful source. The helper never replays builds or tests. Run `bash tests/ci/test_install_ci_ubuntu_packages.sh` to exercise the failure cases offline.
