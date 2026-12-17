"""Sphinx configuration for ThermocoupleCalculator."""

from pathlib import Path

project = "ThermocoupleCalculator"
extensions = ["breathe", "sphinxcontrib.mermaid"]

breathe_projects = {
    "ThermocoupleCalculator": str(Path(__file__).resolve().parent.parent / "build" / "docs" / "doxygen" / "xml")
}
breathe_default_project = "ThermocoupleCalculator"

# Breathe emits unresolved identifier references for C++ literal suffixes.
nitpick_ignore = [
    ("cpp:identifier", suffix)
    for suffix in ("_Temp", "_mV", "_C", "_K", "_F", "_milliV")
]

html_theme = "alabaster"
