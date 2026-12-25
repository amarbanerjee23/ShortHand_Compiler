"""Exercise CI retry decisions without a token, a real delay or network access."""

import re
import unittest
from pathlib import Path
from unittest.mock import Mock, patch
from urllib.error import HTTPError

import retry_ci


REPO = "owner/project"
RUN = "actions/runs/42"
DIAGNOSTIC = "The job was not acquired by Runner of type hosted even after multiple attempts"


def unassigned(name, job_id):
    return dict(name=name, status="completed", conclusion="cancelled",
                runner_id=0, runner_name="", steps=[],
                check_run_url=f"https://api.github.com/repos/{REPO}/check-runs/{job_id}")


class RetryTest(unittest.TestCase):
    def setUp(self):
        self.event = dict(id=42, run_attempt=1, conclusion="failure", event="push",
                          head_branch="feat/ci", head_sha="a" * 40,
                          pull_requests=[dict(number=148)],
                          head_repository={"full_name": REPO})
        self.mac = unassigned("macos-arm64", 7)
        self.gate = dict(name="ubuntu", status="completed", conclusion="failure", steps=[
            dict(name="Set up job", conclusion="success"),
            dict(name="Verify mandatory CI DAG results", conclusion="failure"),
            dict(name="Publish event-specific CI status", conclusion="success"),
            dict(name="Complete job", conclusion="success"),
        ])
        self.jobs = [self.mac, self.gate, dict(name="ubuntu-core", status="completed",
                                              conclusion="success"),
                     dict(name="build-release", status="completed", conclusion="skipped")]
        self.annotations = {7: [dict(message=DIAGNOSTIC)], 8: [dict(message=DIAGNOSTIC)]}
        self.head = dict(ref="feat/ci", sha="a" * 40, repo={"full_name": REPO})
        self.pulls = [dict(head=self.head, number=148)]
        self.live = dict(status="completed", path=".github/workflows/ci.yml")
        self.truncated = False
        self.writes = []
        self.waits = []

    def api(self, path, *, method="GET"):
        if method != "GET":
            self.writes.append((method, path))
        elif path == f"{RUN}/attempts/{self.event['run_attempt']}/jobs?per_page=100":
            return dict(jobs=self.jobs, total_count=len(self.jobs) + int(self.truncated))
        elif path.startswith("check-runs/"):
            self.assertRegex(path, r"^check-runs/[78]/annotations\?per_page=100$")
            return self.annotations[int(path.split("/")[1])]
        elif path == RUN:
            return {**self.event, **self.live}
        elif path == "git/ref/heads/feat/ci":
            return dict(object={"sha": self.head["sha"]})
        elif path == "pulls?state=open&head=owner%3Afeat%2Fci":
            return self.pulls
        else:
            self.fail(f"Unexpected GitHub request {path}")

    def check(self, delay=None):
        self.waits.clear()
        self.writes.clear()
        retry_ci.retry(self.event, REPO, self.api, self.waits.append)
        expected = [("POST", RUN + "/rerun-failed-jobs")] if delay else []
        self.assertEqual(self.writes, expected)
        if delay:
            self.assertEqual(self.waits, [delay])

    def test_merge_and_branch_push_retry_both_macos_jobs(self):
        self.jobs.extend([unassigned("cpu-packages / macos-arm64", 8),
                          dict(name="cpu-packages / candidate-bundles",
                               status="completed", conclusion="skipped")])
        self.check(60)
        self.annotations[8] = []
        self.check()

    def test_pr_retry_and_cap_including_manual_attempts(self):
        self.event["event"] = "pull_request"
        self.check(60)
        self.event["run_attempt"] = 2
        self.check(120)
        self.event["run_attempt"] = 3
        self.check()
        self.assertFalse(self.waits)

    def test_failed_unassigned_job_with_diagnostic(self):
        self.mac.update(conclusion="failure", runner_id=None, runner_name=None)
        self.check(60)

    def test_ignore_cancelled_successful_unrelated_and_fork_runs(self):
        for field, value in (("conclusion", "cancelled"), ("conclusion", "success"),
                             ("event", "workflow_dispatch"), ("head_repository", None),
                             ("head_repository", {"full_name": "fork/project"})):
            with self.subTest(field=field, value=value), patch.dict(self.event, {field: value}):
                retry_ci.retry(self.event, REPO, self.fail, self.fail)

    def test_capacity_notice_server_error_and_empty_steps_are_insufficient(self):
        for message in ("Internal server error", "Due to capacity constraints",
                        "The operation was canceled.", ""):
            self.annotations[7] = [dict(message=message)]
            self.check()

    def test_started_or_timed_out_job_is_never_retried(self):
        for key, value in (("steps", [dict(name="Test", conclusion="failure")]),
                           ("runner_id", 12), ("runner_name", "hosted"),
                           ("status", "queued"), ("conclusion", "timed_out")):
            with self.subTest(field=key), patch.dict(self.mac, {key: value}):
                self.check()

    def test_mixed_failure_or_skipped_mandatory_job_vetoes_rerun(self):
        for result in ("cancelled", "failure", "skipped", "timed_out"):
            with patch.dict(self.jobs[2], conclusion=result, runner_id=123, steps=[]):
                self.check()

    def test_aggregate_failure_without_an_unassigned_runner(self):
        self.jobs.remove(self.mac)
        self.check()

    def test_status_publication_or_other_gate_error(self):
        with patch.dict(self.gate["steps"][2], conclusion="failure"):
            self.check()
        with patch.dict(self.gate["steps"][1], name="Compile"):
            self.check()
        with patch.dict(self.gate["steps"][1], conclusion="cancelled"):
            self.check()

    def test_partial_job_list(self):
        self.truncated = True
        self.check()

    def test_manual_retry_or_changed_run_during_backoff(self):
        for key, value in (("run_attempt", 2), ("status", "in_progress"),
                           ("conclusion", "success"), ("head_sha", "b" * 40),
                           ("path", ".github/workflows/other.yml")):
            with self.subTest(field=key), patch.dict(self.live, {key: value}):
                self.check()
                self.assertEqual(self.waits, [60])

    def test_superseded_push_and_pr(self):
        self.head["sha"] = "b" * 40
        self.check()
        self.event["event"] = "pull_request"
        self.check()

    def test_deleted_branch(self):
        error = HTTPError("url", 404, "deleted", {}, None)
        self.assertFalse(retry_ci.current_head(self.event, REPO, Mock(side_effect=error)))

    def test_closed_ambiguous_or_replaced_pr(self):
        self.event["event"] = "pull_request"
        self.pulls[0]["number"] = 149
        self.check()
        self.pulls.append(dict(head=self.head, number=148))
        self.check()
        self.pulls.clear()
        self.check()

    def test_api_error_does_not_request_a_rerun(self):
        error = HTTPError("url", 503, "unavailable", {}, None)
        api = Mock(side_effect=[dict(jobs=self.jobs, total_count=len(self.jobs)), error])
        with self.assertRaises(HTTPError):
            retry_ci.retry(self.event, REPO, api, self.fail)
        self.assertEqual(api.call_count, 2)
        self.assertEqual(api.call_args.args, ("check-runs/7/annotations?per_page=100",))

    def test_rerun_is_sent_only_once_to_the_repository_api(self):
        env = {"GH_TOKEN": "test", "GITHUB_REPOSITORY": REPO}
        with patch.dict("os.environ", env), patch("retry_ci.urlopen") as send:
            send.return_value.__enter__.return_value.status = 201
            retry_ci.github(RUN + "/rerun-failed-jobs", method="POST")
            send.assert_called_once()
            request = send.call_args.args[0]
            self.assertEqual(request.get_method(), "POST")
            self.assertEqual(request.full_url, f"https://api.github.com/repos/{REPO}/{RUN}/rerun-failed-jobs")
            self.assertEqual(request.get_header("Authorization"), "Bearer test")

    def test_macos_jobs_share_a_non_cancelling_queue_per_source_commit(self):
        workflows = Path(__file__).resolve().parents[1] / ".github/workflows"
        for filename in ("ci.yml", "cpu-packages.yml"):
            with self.subTest(workflow=filename):
                text = (workflows / filename).read_text()
                job = text.split("\n  macos-arm64:\n", 1)[1]
                job = re.split(r"\n  \S", job, maxsplit=1)[0]
                self.assertIn("    runs-on: macos-15\n", job)
                self.assertIn(
                    "    concurrency:\n"
                    "      group: macos-arm64-${{ github.workflow }}-"
                    "${{ github.event.pull_request.head.sha || github.sha }}\n"
                    "      queue: max\n",
                    job,
                )
                self.assertNotIn("cancel-in-progress: true", job)
                self.assertNotIn("continue-on-error: true", job)

    def test_workflow_uses_only_trusted_checkout_and_has_no_status_write(self):
        workflows = Path(__file__).resolve().parents[1] / ".github/workflows"
        text = (workflows / "retry-ci.yml").read_text()
        for required in ("workflow_run:", "workflows: [ci]", "types: [completed]",
                         "ref: ${{ github.sha }}", "persist-credentials: false",
                         "python3 -I scripts/retry_ci.py"):
            self.assertIn(required, text)
        self.assertEqual([line.strip() for line in text.splitlines()
                          if line.endswith(": write")], ["actions: write"])
        self.assertNotIn("workflow_run.head_sha", text)
        self.assertNotIn("download-artifact", text)
        ci = (workflows / "ci.yml").read_text()
        for step in (retry_ci.VERIFY, retry_ci.PUBLISH):
            self.assertIn("- name: " + step, ci)


if __name__ == "__main__":
    unittest.main()
