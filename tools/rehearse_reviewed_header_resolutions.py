"""Stage reviewed header resolutions in a disposable, detached merge worktree."""
import argparse
import hashlib
import json
import os
import pathlib
import subprocess
import tempfile

def git(cwd, *args, check=True):
    return subprocess.run(["git", *args], cwd=cwd, text=True,
                          capture_output=True, check=check)

def resolve_header(base, audio, dragon, insertions):
    # Reconstruct the dragon side as well as the combined side; never silently
    # drop a deletion or overwrite an unrelated audio-side change.
    def apply(text):
        lines = text.splitlines(keepends=True)
        for entry in insertions:
            anchor = entry["after"]
            matches = [i for i, line in enumerate(lines) if line.rstrip("\r\n") == anchor]
            if len(matches) != 1:
                raise ValueError("missing or ambiguous anchor: " + anchor)
            lines[matches[0]+1:matches[0]+1] = [line+"\n" for line in entry["lines"]]
        return "".join(lines)
    if apply(base) != dragon:
        raise ValueError("reviewed insertions no longer reconstruct dragon header")
    return apply(audio)

def resolve_replacements(base, audio, dragon, replacements, audio_replacements=None):
    def apply(text, edits):
        for edit in edits:
            if text.count(edit["old"]) != 1:
                raise ValueError("missing or ambiguous replacement anchor")
            text = text.replace(edit["old"], edit["new"], 1)
        return text
    if apply(base, replacements) != dragon:
        raise ValueError("reviewed replacements no longer reconstruct dragon source")
    return apply(audio, replacements if audio_replacements is None else audio_replacements)

def validate_combined(worktree, output):
    # Run on the reconciled tree, not the individual source branches.
    commands = [
        ("source-contracts", ["python3", "tools/check_unreal_source.py"]),
        ("audio-bank", ["python3", "tools/test_moonfall_sfx.py"]),
        ("dragon-audio", ["python3", "tools/test_dragon_audio_bridge.py"]),
        ("modal-panels", ["python3", "-m", "unittest", "-v", "tools.test_unreal_modal_panels"]),
        ("talent-ui", ["python3", "tools/test_unreal_talent_ui.py"]),
        ("live-menu", ["python3", "tools/test_unreal_live_menu_damage.py"]),
        ("living-world", ["python3", "-m", "unittest", "-v", "tools.test_unreal_living_world_runtime"]),
        ("combat-integrity", ["python3", "-m", "unittest", "-v", "tools.test_unreal_combat_integrity"]),
        ("dragon-rules", ["bash", "tools/run_unreal_sanitizer.sh", "tools/test_unreal_dragon_rules.cpp"]),
        ("legacy-dragons", ["bash", "tools/run_unreal_sanitizer.sh", "tools/test_unreal_dragons.cpp"]),
    ]
    results = []
    for name, command in commands:
        try:
            result = subprocess.run(command, cwd=worktree, text=True,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                    timeout=180, check=False)
            code, log = result.returncode, result.stdout
        except subprocess.TimeoutExpired as exc:
            code = 124
            log = (exc.stdout or b"").decode("utf-8", errors="replace") if isinstance(exc.stdout, bytes) else (exc.stdout or "")
            log += "\nValidation timed out.\n"
        except OSError as exc:
            code, log = 127, str(exc)
        (output / (name + ".log")).write_text(log, encoding="utf-8")
        print(f"Combined validation {name}: exit {code}", flush=True)
        if code:
            print(log[-3000:], flush=True)
        results.append({"name": name, "exit_code": code, "passed": code == 0})
    return results

def export_verified_patch(worktree, output, manifest, expected_tree):
    # The candidate is portable without any write access to the source branches.
    if git(worktree, "write-tree").stdout.strip() != expected_tree:
        raise ValueError("staged tree changed during validation")
    if git(worktree, "diff", "--quiet", "--", check=False).returncode != 0:
        raise ValueError("validation modified tracked files")
    patch = subprocess.check_output(
        ["git", "diff", "--cached", "--binary", "--full-index",
         "--no-ext-diff", "--no-textconv", "--no-renames", manifest["audio"], "--"],
        cwd=worktree)
    if not patch:
        raise ValueError("empty integration patch")
    # Verify application against the exact audio parent using a separate index.
    # No checkout, branch update, commit, or push is needed.
    with tempfile.TemporaryDirectory(prefix="moonfall-patch-index-") as tmp:
        env = dict(os.environ, GIT_INDEX_FILE=str(pathlib.Path(tmp) / "index"))
        subprocess.run(["git", "read-tree", manifest["audio"]],
                       cwd=worktree, env=env, check=True)
        subprocess.run(["git", "apply", "--cached", "--binary", "--whitespace=nowarn", "-"],
                       input=patch, cwd=worktree, env=env, check=True)
        restored = subprocess.check_output(["git", "write-tree"], cwd=worktree,
                                           env=env, text=True).strip()
        if restored != expected_tree:
            raise ValueError("integration patch reconstruction mismatch")
    filename = "moonfall-verified-integration.patch"
    (output / filename).write_bytes(patch)
    return {"file": filename, "sha256": hashlib.sha256(patch).hexdigest(),
            "bytes": len(patch), "base_commit": manifest["audio"],
            "dragon_commit": manifest["dragon"], "reconstructed_tree": restored,
            "native_unreal_compilation_verified": False}

def export_verified_bundle(worktree, output, manifest, expected_tree):
    # Preserve both parent histories in a portable integration commit, without
    # updating a development branch or pushing anything from CI.
    commit = git(worktree, "-c", "user.name=Moonfall Integration CI",
                 "-c", "user.email=integration@example.invalid", "commit-tree",
                 expected_tree, "-p", manifest["audio"], "-p", manifest["dragon"],
                 "-m", "Moonfall combined integration candidate",
                 "-m", "All ten portable suites passed; native compilation unverified.").stdout.strip()
    provenance = git(worktree, "show", "-s", "--format=%T %P", commit).stdout.strip().split()
    if provenance != [expected_tree, manifest["audio"], manifest["dragon"]]:
        raise ValueError("integration commit provenance mismatch")
    filename = "moonfall-verified-integration.bundle"
    bundle = output / filename
    with tempfile.TemporaryDirectory(prefix="moonfall-bundle-ref-") as tmp:
        ref = "refs/heads/moonfall-candidate-" + pathlib.Path(tmp).name
        git(worktree, "update-ref", ref, commit, "")
        try:
            git(worktree, "bundle", "create", str(bundle), ref,
                "^" + manifest["audio"], "^" + manifest["dragon"])
            git(worktree, "bundle", "verify", str(bundle))
            heads = git(worktree, "bundle", "list-heads", str(bundle)).stdout.splitlines()
            if heads != [commit + " " + ref]:
                raise ValueError("bundle ref provenance mismatch")
        finally:
            git(worktree, "update-ref", "-d", ref, commit)
    payload = bundle.read_bytes()
    return {"file": filename, "sha256": hashlib.sha256(payload).hexdigest(),
            "bytes": len(payload), "commit": commit, "ref": ref,
            "tree": expected_tree, "parents": provenance[1:],
            "native_unreal_compilation_verified": False}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=pathlib.Path, required=True)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--validate", action="store_true", help="Run portable checks on the combined worktree")
    args = parser.parse_args()
    manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
    repo = pathlib.Path(git(None, "rev-parse", "--show-toplevel").stdout.strip())
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    report = {"resolved": [], "remaining": [], "base": manifest["base"],
              "audio": manifest["audio"], "dragon": manifest["dragon"]}
    with tempfile.TemporaryDirectory(prefix="moonfall-integration-") as tmp:
        worktree = pathlib.Path(tmp) / "scratch"
        git(repo, "worktree", "add", "--detach", str(worktree), manifest["audio"])
        try:
            actual_base = git(worktree, "merge-base", manifest["audio"], manifest["dragon"]).stdout.strip()
            if actual_base != manifest["base"]:
                raise ValueError("merge base changed")
            merge = git(worktree, "-c", "user.name=Moonfall Integration Rehearsal",
                        "-c", "user.email=integration@example.invalid",
                        "merge", "--no-commit", "--no-ff", manifest["dragon"], check=False)
            if merge.returncode not in (0, 1):
                raise RuntimeError(merge.stderr)
            def conflicts():
                return git(worktree, "diff", "--name-only", "--diff-filter=U").stdout.splitlines()
            report["initial_conflicts"] = conflicts()
            for entry in manifest["files"]:
                path = entry["path"]
                if path not in report["initial_conflicts"]:
                    raise ValueError("expected conflicted path absent: " + path)
                refs = [f":{stage}:{path}" for stage in (1, 2, 3)]
                actual = [git(worktree, "rev-parse", ref).stdout.strip() for ref in refs]
                if actual != entry["blobs"]:
                    raise ValueError("reviewed blob mismatch: " + path)
                sources = [git(worktree, "show", ref).stdout for ref in refs]
                if "replacements" in entry:
                    merged = resolve_replacements(*sources, entry["replacements"],
                                                  entry.get("audio_replacements"))
                else:
                    merged = resolve_header(*sources, entry["insertions"])
                (worktree / path).write_text(merged, encoding="utf-8")
                git(worktree, "add", "--", path)
                (output / pathlib.Path(path).name).write_text(merged, encoding="utf-8")
                report["resolved"].append(path)
            report["remaining"] = conflicts()
            # Git's clean text merge can still introduce duplicate declarations.
            # The expanded living-world inn implementation is authoritative.
            if not report["remaining"]:
                hero = worktree / "MoonfallUnreal/Source/MoonfallUnreal/MoonfallHeroPawn.h"
                text = hero.read_text(encoding="utf-8")
                legacy = (
                    " bool bResidentInnMenu=false;\n"
                    " int32 PendingInnService=INDEX_NONE;\n"
                    " int64 InnReviewPrice=0,InnReviewWallet=-1;\n"
                    " double InnReviewAfter=0.0;\n"
                    " FName InnReviewResident=NAME_None;\n"
                    " bool CanOpenInnServices() const;\n"
                    " int64 GetInnQuote(int32 Service) const;\n"
                    " FString GetInnServiceText(int32 Service) const;\n"
                    " FString GetInnStatusText() const;\n"
                    " bool ChooseInnService(int32 Choice);\n"
                    " void ClearInnReview();\n"
                )
                if text.count(legacy) != 1:
                    raise ValueError("unexpected legacy inn header layout")
                text = text.replace(legacy, "", 1)
                for anchor in ("bool CanOpenInnServices() const;", "bool ChooseInnService(int32 Choice);",
                               "int32 PendingInnService=INDEX_NONE;", "bool bDragonBestiaryOpen=false;",
                               "bool bInnDrinksMenu=false;"):
                    if text.count(anchor) != 1:
                        raise ValueError("missing or duplicate merged declaration: " + anchor)
                hero.write_text(text, encoding="utf-8")
                git(worktree, "add", "--", str(hero.relative_to(worktree)))
                (output / hero.name).write_text(text, encoding="utf-8")
                report["semantic_cleanup"] = [str(hero.relative_to(worktree))]
                # The dragon-side source check was auto-merged with a now
                # superseded inn submenu. Keep every original quest guard and
                # verify the actual drinks and conversation modal guards.
                source_check = worktree / "tools/check_unreal_source.py"
                check_text = source_check.read_text(encoding="utf-8")
                old_guards = '"!Hero->bResidentMerchantMenu", "!Hero->bResidentInnMenu")'
                new_guards = '"!Hero->bResidentMerchantMenu", "!Hero->bInnDrinksMenu", "!Hero->bResidentTopicsMenu")'
                old_reward = 'self.assertIn("else if (bQuestRewardVisible)", hud)'
                new_reward = 'self.assertIn("else if (bQuestRewardVisible && !Hero->bResidentTopicsMenu)", hud)'
                start = check_text.index("    def test_resident_quest_reward_preview_respects_contract_state(")
                end = check_text.find("\n    def ", start + 1)
                if end == -1:
                    end = len(check_text)
                contract = check_text[start:end]
                for before, after in ((old_guards, new_guards), (old_reward, new_reward)):
                    old_count, new_count = contract.count(before), contract.count(after)
                    if old_count == 1 and new_count == 0:
                        contract = contract.replace(before, after, 1)
                    elif old_count != 0 or new_count != 1:
                        raise ValueError(f"unexpected quest reward regression anchor {before!r}: old={old_count}, new={new_count}")
                if "bResidentInnMenu" in contract or 'self.assertNotIn("||", reward_gate)' not in contract:
                    raise ValueError("quest reward regression safety contract changed")
                check_text = check_text[:start] + contract + check_text[end:]
                source_check.write_text(check_text, encoding="utf-8")
                git(worktree, "add", "--", str(source_check.relative_to(worktree)))
                report["semantic_cleanup"].append(str(source_check.relative_to(worktree)))
                report["combined_tree"] = git(worktree, "write-tree").stdout.strip()
                if args.validate:
                    report["validation"] = validate_combined(worktree, output)
                    report["validation_passed"] = all(x["passed"] for x in report["validation"])
                    if report["validation_passed"]:
                        report["verified_patch"] = export_verified_patch(worktree, output, manifest, report["combined_tree"])
                        report["verified_bundle"] = export_verified_bundle(worktree, output, manifest, report["combined_tree"])
            if set(report["initial_conflicts"]) - set(report["remaining"]) != set(report["resolved"]):
                raise RuntimeError("unexpected conflict state change")
        finally:
            git(repo, "worktree", "remove", "--force", str(worktree))
    (output / "report.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 1 if report["remaining"] or (args.validate and not report.get("validation_passed")) else 0

if __name__ == "__main__":
    raise SystemExit(main())
