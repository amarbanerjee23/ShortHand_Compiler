"""Retry CI only when GitHub could not assign a hosted runner."""

import json
import os
import time
from urllib.error import HTTPError
from urllib.parse import quote, urlencode
from urllib.request import Request, urlopen

BACKOFF = {1: 60, 2: 120}  # Original attempt + at most two reruns, including manual ones.
UNASSIGNED = "the job was not acquired by runner of type hosted"
VERIFY = "Verify mandatory CI DAG results"
PUBLISH = "Publish event-specific CI status"


def github(path, *, method="GET"):
    request = Request(
        f"https://api.github.com/repos/{os.environ['GITHUB_REPOSITORY']}/{path}",
        method=method,
        headers={
            "Accept": "application/vnd.github+json",
            "Authorization": "Bearer " + os.environ["GH_TOKEN"],
            "X-GitHub-Api-Version": "2022-11-28",
        },
    )
    with urlopen(request, timeout=20) as response:
        if method == "GET":
            return json.load(response)
        if response.status != 201:
            raise RuntimeError(f"Unexpected rerun response {response.status}")


def failed_dependency_gate(job):
    # The final status job reports the upstream failure. A broken status
    # publisher or any additional failing step must still veto the rerun.
    if job["name"] != "ubuntu" or job["conclusion"] != "failure":
        return False
    steps = job["steps"]
    errors = [(s["name"], s["conclusion"]) for s in steps if s["conclusion"] != "success"]
    return errors == [(VERIFY, "failure")] and any(s["name"] == PUBLISH for s in steps)


def runner_failure_only(page, api):
    jobs = page["jobs"]
    if len(jobs) != page["total_count"]:
        return False  # Never decide from partial results.
    found = False
    for job in jobs:
        if job["status"] != "completed":
            return False
        result = job["conclusion"]
        if result == "success" or failed_dependency_gate(job):
            continue
        if result == "skipped" and job["name"] in (
            "cpu-packages / candidate-bundles", "build-release"
        ):
            continue
        if (
            result not in ("cancelled", "failure")
            or job["steps"] != []
            or job["runner_id"] not in (0, None)
            or job["runner_name"]
        ):
            return False
        # Cancellation alone is ambiguous. Only trust the platform diagnostic
        # from the check belonging to this job, never logs or PR-supplied text.
        check_id = int(job["check_run_url"].rsplit("/", 1)[1])
        annotations = api(f"check-runs/{check_id}/annotations?per_page=100")
        if not any(UNASSIGNED in a["message"].lower() for a in annotations):
            return False
        found = True
    return found


def current_head(run, repo, api):
    branch, sha = run["head_branch"], run["head_sha"]
    if run["event"] == "push":
        try:
            ref = api("git/ref/heads/" + quote(branch, safe="/"))
        except HTTPError as exc:
            if exc.code == 404:  # Branch deleted or tag push.
                return False
            raise
        return ref["object"]["sha"] == sha

    owner = repo.split("/")[0]
    query = urlencode({"state": "open", "head": f"{owner}:{branch}"})
    pulls = api("pulls?" + query)
    if len(pulls) != 1:
        return False
    head = pulls[0]["head"]
    numbers = [pr["number"] for pr in run["pull_requests"]]
    return (
        head["repo"]["full_name"] == repo and head["ref"] == branch
        and head["sha"] == sha and (not numbers or numbers == [pulls[0]["number"]])
    )


def retry(event, repo, api=github, sleep=time.sleep):
    attempt = event["run_attempt"]
    if (
        attempt not in BACKOFF or event["conclusion"] != "failure"
        or event["event"] not in ("push", "pull_request")
        or (event.get("head_repository") or {}).get("full_name") != repo
    ):
        return "Ineligible event or retry limit reached."

    path = f"actions/runs/{int(event['id'])}"
    page = api(f"{path}/attempts/{attempt}/jobs?per_page=100")
    if not runner_failure_only(page, api):
        return "No confirmed runner-only failure."

    # Give capacity time to recover. Recheck after the delay so newer commits
    # and manual reruns take precedence over this completion event.
    sleep(BACKOFF[attempt])
    run = api(path)
    fields = ("id", "run_attempt", "conclusion", "event", "head_sha", "head_branch")
    if (
        run["path"] != ".github/workflows/ci.yml" or run["status"] != "completed"
        or (run.get("head_repository") or {}).get("full_name") != repo
        or any(run[k] != event[k] for k in fields)
        or not current_head(event, repo, api)
    ):
        return "Run has changed or is no longer current."

    api(f"{path}/rerun-failed-jobs", method="POST")
    return f"Requested CI attempt {attempt + 1} for run {run['id']} after runner assignment failed."


if __name__ == "__main__":
    with open(os.environ["GITHUB_EVENT_PATH"], encoding="utf-8") as stream:
        trigger = json.load(stream)["workflow_run"]
    print(retry(trigger, os.environ["GITHUB_REPOSITORY"]))
