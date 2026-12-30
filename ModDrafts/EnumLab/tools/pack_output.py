"""Allow the offline suite to regenerate fixtures without changing a prepared test."""
from pathlib import Path
import sys


def destination(default):
    if len(sys.argv) == 1:
        return default
    if len(sys.argv) != 3 or sys.argv[1] != "--scratch":
        raise SystemExit("Expected --scratch <fresh directory under EnumLab/out>")
    root = Path(sys.argv[2]).resolve(strict=True)
    if root.parent != default.parent.resolve() or not root.name.startswith("suite-"):
        raise ValueError("Invalid scratch directory")
    folder = root / default.name
    folder.mkdir()
    return folder
