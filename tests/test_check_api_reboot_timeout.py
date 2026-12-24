"""Merged configuration of the substitution api_reboot_timeout (#190), for both boards.

Needs esphome (pip install -r requirements-ci.txt). `esphome config` only validates and merges; nothing is compiled.
Run: python3 -m unittest discover -s tests -p 'test_check_*.py'
"""
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

import yaml

ESPHOME_DIR = Path(__file__).resolve().parent.parent / "esphome"
ENTRY_POINTS = ("ci_heatingpump_s3.yaml", "ci_heatingpump_esp32.yaml")


def merged_config(entry: str, value: str | None = None, hard_coded: bool = False) -> str:
    """The merged configuration, with `value` set as the user would set it.

    `hard_coded`: with common.yaml as it was before #190, the time-out written out as 15min.
    """
    with tempfile.TemporaryDirectory() as tmp:
        config_dir = Path(tmp) / "esphome"
        shutil.copytree(ESPHOME_DIR, config_dir, ignore=shutil.ignore_patterns(".esphome", "secrets.yaml"))
        shutil.copy(config_dir / "ci_secrets.yaml", config_dir / "secrets.yaml")
        if hard_coded:
            common = config_dir / "ha-stiebel-control" / "common.yaml"
            text = common.read_text(encoding="utf-8")
            changed = text.replace("reboot_timeout: ${api_reboot_timeout}", "reboot_timeout: 15min")
            changed = re.sub(r"^  api_reboot_timeout:.*\n", "", changed, flags=re.M)
            if changed.count("api_reboot_timeout") or changed == text:
                raise AssertionError("common.yaml no longer uses the substitution as this test expects")
            common.write_text(changed, encoding="utf-8")
        if value is not None:
            path = config_dir / entry
            text = path.read_text(encoding="utf-8")
            path.write_text(text.replace("substitutions:\n", f'substitutions:\n  api_reboot_timeout: "{value}"\n', 1),
                            encoding="utf-8")
        result = subprocess.run(["esphome", "config", str(config_dir / entry)], capture_output=True, text=True)
    if result.returncode != 0:
        raise AssertionError(result.stdout + result.stderr)
    # Paths into the temporary folder differ from run to run.
    return result.stdout.replace(str(Path(tmp).resolve()), "").replace(tmp, "")


def reboot_timeout(entry: str, value: str | None = None) -> str:
    """api.reboot_timeout in the merged configuration."""
    in_api = False
    for line in merged_config(entry, value).splitlines():
        if not line.startswith(" "):
            in_api = line == "api:"
        elif in_api and line.startswith("  reboot_timeout: "):
            return line.split(": ", 1)[1]
    raise AssertionError("no api.reboot_timeout in the merged configuration")


class TaggedLoader(yaml.SafeLoader):
    """Reads ESPHome's own tags (!lambda, ...) and keeps their name and value."""


TaggedLoader.add_multi_constructor("!", lambda loader, tag, node: (tag, loader.construct_scalar(node)))


def parsed(config: str) -> dict:
    """Parsed, because `esphome config` does not keep the order of the keys from run to run."""
    return yaml.load(config, Loader=TaggedLoader)


class ApiRebootTimeoutTest(unittest.TestCase):
    def test_default_is_15min(self) -> None:
        for entry in ENTRY_POINTS:
            with self.subTest(entry=entry):
                self.assertEqual(reboot_timeout(entry), "15min")

    def test_default_changes_nothing_else(self) -> None:
        for entry in ENTRY_POINTS:
            with self.subTest(entry=entry):
                now = parsed(merged_config(entry))
                # The substitution itself is the one entry the merged configuration may gain.
                self.assertEqual(now["substitutions"].pop("api_reboot_timeout"), "15min")
                self.assertEqual(now, parsed(merged_config(entry, hard_coded=True)))

    def test_own_value_arrives(self) -> None:
        # 0s switches the reboot off; 1h shows that the value is not limited to on/off.
        for entry in ENTRY_POINTS:
            for value, merged in (("0s", "0s"), ("1h", "1h")):
                with self.subTest(entry=entry, value=value):
                    self.assertEqual(reboot_timeout(entry, value), merged)


if __name__ == "__main__":
    unittest.main()
