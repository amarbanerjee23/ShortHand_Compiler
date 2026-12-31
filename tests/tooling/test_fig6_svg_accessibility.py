#!/usr/bin/env python3
"""Verify WCAG 2.2 SC 1.4.1 non-color encodings (patterns + short tags) in Figure 6 SVG."""
from __future__ import annotations

import hashlib
import importlib.util
import json
import pathlib
import re
import unittest
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parents[2]
DOCS_FIG6 = ROOT / "docs/benchmark_results/figures/fig6_systems_languages_comparison.svg"
EXP_DIR = ROOT / "experiments/energy/results/2026-11-09-antigravity-run"
EXP_FIG6 = EXP_DIR / "figures/fig6_systems_languages_comparison.svg"
SHA256SUMS = EXP_DIR / "SHA256SUMS.json"
SYS_REPORT = EXP_DIR / "systems-languages/report.json"
GENERATOR = ROOT / "scripts/generate_sota_comparison_graphs.py"

SVG_NS = "{http://www.w3.org/2000/svg}"
URL_PATTERN_RE = re.compile(r"^url\(#([A-Za-z0-9_-]+)\)$")

EXPECTED_PATTERNS = {
    "fig6-pat-solid",
    "fig6-pat-diag-right",
    "fig6-pat-diag-left",
    "fig6-pat-hstripe",
    "fig6-pat-vstripe",
    "fig6-pat-crosshatch",
}

PANEL_B_SERIES = {
    "C11": "fig6-pat-diag-right",
    "Rs": "fig6-pat-diag-left",
    "C++": "fig6-pat-solid",
    "SH": "fig6-pat-hstripe",
    "Py": "fig6-pat-vstripe",
}

PANEL_C_SERIES = {
    "C++": "fig6-pat-solid",
    "C11": "fig6-pat-diag-right",
    "Rs": "fig6-pat-diag-left",
    "SH": "fig6-pat-hstripe",
    "OB": "fig6-pat-vstripe",
    "OA": "fig6-pat-crosshatch",
}


def _extract_pattern_id(fill: str | None) -> str:
    assert fill is not None, "Expected pattern fill attribute, got None"
    match = URL_PATTERN_RE.match(fill)
    assert match is not None, f"Expected fill='url(#...)', got {fill!r}"
    return match.group(1)


class TestFig6SvgAccessibility(unittest.TestCase):
    def setUp(self) -> None:
        self.docs_svg_text = DOCS_FIG6.read_text(encoding="utf-8")
        self.exp_svg_text = EXP_FIG6.read_text(encoding="utf-8")
        self.root = ET.fromstring(self.docs_svg_text)

    def test_docs_and_experiment_figures_match_generator(self) -> None:
        self.assertEqual(
            self.docs_svg_text,
            self.exp_svg_text,
            "docs and experiment copies of fig6_systems_languages_comparison.svg must match",
        )
        spec = importlib.util.spec_from_file_location("generate_sota_comparison_graphs", GENERATOR)
        assert spec is not None and spec.loader is not None
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        report = json.loads(SYS_REPORT.read_text(encoding="utf-8"))
        regenerated = module.render_fig6_systems_languages_comparison(report)
        self.assertEqual(
            self.docs_svg_text,
            regenerated,
            "Committed fig6 SVG must match output of render_fig6_systems_languages_comparison",
        )

    def test_static_svg_defs_patterns(self) -> None:
        scripts = self.root.findall(f".//{SVG_NS}script")
        self.assertEqual(scripts, [], "Figure 6 SVG must remain static without <script> elements")

        defs = self.root.find(f"{SVG_NS}defs")
        self.assertIsNotNone(defs, "Figure 6 SVG must define a <defs> block for fill patterns")
        assert defs is not None

        patterns = defs.findall(f"{SVG_NS}pattern")
        pattern_ids = set()
        for pat in patterns:
            pid = pat.attrib.get("id")
            self.assertTrue(pid, "Every <pattern> element must have an id")
            self.assertEqual(
                pat.attrib.get("patternUnits"),
                "userSpaceOnUse",
                f"Pattern {pid} must use patternUnits='userSpaceOnUse'",
            )
            pattern_ids.add(pid)

        self.assertEqual(pattern_ids, EXPECTED_PATTERNS)

    def _assert_panel_bars_and_legend(
        self,
        panel: str,
        expected_series: dict[str, str],
        expected_groups: int,
    ) -> None:
        # Distinct pattern per series within the panel
        self.assertEqual(
            len(set(expected_series.values())),
            len(expected_series),
            f"Panel {panel} series must each use a distinct pattern",
        )

        rects = self.root.findall(f".//{SVG_NS}rect")
        texts = self.root.findall(f".//{SVG_NS}text")

        bar_bases = [
            el for el in rects
            if el.attrib.get("data-panel") == panel and el.attrib.get("data-role") == "bar-base"
        ]
        bar_patterns = [
            el for el in rects
            if el.attrib.get("data-panel") == panel and el.attrib.get("data-role") == "bar-pattern"
        ]
        bar_tags = [
            el for el in texts
            if el.attrib.get("data-panel") == panel and el.attrib.get("data-role") == "bar-tag"
        ]

        expected_bar_count = expected_groups * len(expected_series)
        self.assertEqual(len(bar_bases), expected_bar_count)
        self.assertEqual(len(bar_patterns), expected_bar_count)
        self.assertEqual(len(bar_tags), expected_bar_count)

        for base, overlay, tag in zip(bar_bases, bar_patterns, bar_tags, strict=True):
            series = base.attrib["data-series"]
            self.assertIn(series, expected_series)
            self.assertEqual(overlay.attrib["data-series"], series)
            self.assertEqual(tag.attrib["data-series"], series)

            # Overlay geometry matches base bar geometry
            for attr in ("x", "y", "width", "height"):
                self.assertEqual(
                    overlay.attrib[attr],
                    base.attrib[attr],
                    f"Panel {panel} {series} pattern overlay {attr} mismatch",
                )

            # Pattern reference matches expected defined pattern
            pid = _extract_pattern_id(overlay.attrib.get("fill"))
            self.assertEqual(pid, expected_series[series])
            self.assertIn(pid, EXPECTED_PATTERNS)

            # Short tag text is visible and centered below the bar
            self.assertEqual((tag.text or "").strip(), series)
            bx = float(base.attrib["x"])
            bw = float(base.attrib["width"])
            by_bottom = float(base.attrib["y"]) + float(base.attrib["height"])
            self.assertAlmostEqual(float(tag.attrib["x"]), bx + bw / 2.0, places=1)
            self.assertGreater(float(tag.attrib["y"]), by_bottom)

        # Verify legend swatches and code-prefixed labels
        leg_bases = [
            el for el in rects
            if el.attrib.get("data-panel") == panel and el.attrib.get("data-role") == "legend-swatch-base"
        ]
        leg_patterns = [
            el for el in rects
            if el.attrib.get("data-panel") == panel and el.attrib.get("data-role") == "legend-swatch-pattern"
        ]
        leg_labels = [
            el for el in texts
            if el.attrib.get("data-panel") == panel and el.attrib.get("data-role") == "legend-label"
        ]

        self.assertEqual(len(leg_bases), len(expected_series))
        self.assertEqual(len(leg_patterns), len(expected_series))
        self.assertEqual(len(leg_labels), len(expected_series))

        seen_legend_series: set[str] = set()
        for base, overlay, label in zip(leg_bases, leg_patterns, leg_labels, strict=True):
            series = base.attrib["data-series"]
            seen_legend_series.add(series)
            self.assertEqual(overlay.attrib["data-series"], series)
            self.assertEqual(label.attrib["data-series"], series)

            for attr in ("x", "y", "width", "height"):
                self.assertEqual(overlay.attrib[attr], base.attrib[attr])

            pid = _extract_pattern_id(overlay.attrib.get("fill"))
            self.assertEqual(pid, expected_series[series])

            label_text = (label.text or "").strip()
            self.assertTrue(
                label_text.startswith(f"{series}: "),
                f"Panel {panel} legend label {label_text!r} must start with '{series}: '",
            )

        self.assertEqual(seen_legend_series, set(expected_series.keys()))

    def test_panel_b_patterns_and_tags(self) -> None:
        self._assert_panel_bars_and_legend("B", PANEL_B_SERIES, expected_groups=4)

    def test_panel_c_patterns_and_tags(self) -> None:
        self._assert_panel_bars_and_legend("C", PANEL_C_SERIES, expected_groups=3)

    def test_sha256sums_manifest_matches_fig6(self) -> None:
        manifest = json.loads(SHA256SUMS.read_text(encoding="utf-8"))
        actual_sha = hashlib.sha256(EXP_FIG6.read_bytes()).hexdigest()
        self.assertEqual(
            manifest.get("figures/fig6_systems_languages_comparison.svg"),
            actual_sha,
            "SHA256SUMS.json must record the current SHA-256 of fig6_systems_languages_comparison.svg",
        )


if __name__ == "__main__":
    unittest.main()
