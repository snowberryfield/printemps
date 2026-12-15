"""CLI entry point — wraps printemps::standalone::Standalone(argv).run()."""

from __future__ import annotations

import sys

from . import Standalone


def main() -> int:
    try:
        return int(Standalone(sys.argv).run())
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
