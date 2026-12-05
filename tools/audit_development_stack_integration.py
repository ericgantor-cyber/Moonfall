"""Non-mutating merge rehearsal for separately developed Moonfall stacks."""
import argparse
import json
import pathlib
import subprocess
import sys

def git(*args):
    return subprocess.run(["git", *args], text=True, capture_output=True, check=False)

def required(*args):
    result = git(*args)
    if result.returncode:
        raise RuntimeError(result.stderr.strip() or "git command failed: " + " ".join(args))
    return result.stdout.strip()

def inspect(left, right):
    left_sha = required("rev-parse", "--verify", left + "^{commit}")
    right_sha = required("rev-parse", "--verify", right + "^{commit}")
    base = required("merge-base", left_sha, right_sha)
    def changed(head):
        return set(required("diff", "--name-only", base, head).splitlines())
    lhs, rhs = changed(left_sha), changed(right_sha)
    merge = git("merge-tree", "--write-tree", "--name-only", "--no-messages", left_sha, right_sha)
    if merge.returncode not in (0, 1):
        raise RuntimeError(merge.stderr.strip() or "merge-tree failed")
    lines = merge.stdout.splitlines()
    if not lines or len(lines[0]) not in (40, 64):
        raise RuntimeError("merge-tree did not produce a tree")
    conflicts = sorted(set(x for x in lines[1:] if x))
    return {"left": left_sha, "right": right_sha, "merge_base": base,
            "left_changed": len(lhs), "right_changed": len(rhs),
            "overlap": sorted(lhs & rhs), "left_only": sorted(lhs - rhs),
            "right_only": sorted(rhs - lhs), "clean": merge.returncode == 0,
            "conflicts": conflicts, "rehearsal_tree": lines[0]}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("left")
    parser.add_argument("right")
    parser.add_argument("--output", type=pathlib.Path, required=True)
    args = parser.parse_args()
    report = inspect(args.left, args.right)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("Changed files: %d + %d; overlaps: %d; conflicts: %d" %
          (report["left_changed"], report["right_changed"], len(report["overlap"]), len(report["conflicts"])))
    print("Clean merge rehearsal" if report["clean"] else "Manual conflict resolution required")
    for path in report["conflicts"]:
        print("CONFLICT:", path)
    return 0 if report["clean"] else 1

if __name__ == "__main__":
    sys.exit(main())
