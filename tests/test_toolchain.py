"""Authored, media-free upstream identity and publication-contract checks."""
import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
SPEC = importlib.util.spec_from_file_location("verify_tool", ROOT / "scripts/verify_tool.py")
VERIFY = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(VERIFY)
AUDIT_SPEC = importlib.util.spec_from_file_location("audit_public", ROOT / "scripts/audit_public.py")
AUDIT = importlib.util.module_from_spec(AUDIT_SPEC)
AUDIT_SPEC.loader.exec_module(AUDIT)


class ToolIdentityTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory(prefix="ys3-synthetic-")
        self.addCleanup(self.directory.cleanup)
        self.root = Path(self.directory.name)
        self.git("init", "--quiet")
        self.git("config", "user.name", "Synthetic Test")
        self.git("config", "user.email", "synthetic@example.invalid")
        self.header = self.root / "runtime/include/pce/runtime.hpp"
        self.header.parent.mkdir(parents=True)
        self.header.write_text("inline constexpr unsigned abi_version = 12;\n", encoding="utf-8")
        self.git("add", ".")
        self.git("commit", "--quiet", "-m", "Authored fixture")
        self.revision = self.git("rev-parse", "HEAD")

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.root), *args], stderr=subprocess.PIPE, text=True).strip()

    def test_exact_clean_source_and_abi_pass(self):
        self.assertEqual(VERIFY.verify(self.root, self.revision, 12), {
            "revision": self.revision, "runtime_abi": 12, "tracked_source_clean": True})

    def test_wrong_revision_rejected(self):
        with self.assertRaisesRegex(ValueError, "revision mismatch"):
            VERIFY.verify(self.root, "0" * 40, 12)

    def test_dirty_tracked_source_rejected(self):
        self.header.write_text("inline constexpr unsigned abi_version = 12; // edited\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "tracked source is dirty"):
            VERIFY.verify(self.root, self.revision, 12)

    def test_staged_source_change_rejected(self):
        self.header.write_text("inline constexpr unsigned abi_version = 13;\n", encoding="utf-8")
        self.git("add", ".")
        with self.assertRaisesRegex(ValueError, "tracked source is dirty"):
            VERIFY.verify(self.root, self.revision, 12)

    def test_wrong_committed_abi_rejected(self):
        self.header.write_text("inline constexpr unsigned abi_version = 13;\n", encoding="utf-8")
        self.git("add", ".")
        self.git("commit", "--quiet", "-m", "Different synthetic ABI")
        with self.assertRaisesRegex(ValueError, "runtime ABI mismatch"):
            VERIFY.verify(self.root, self.git("rev-parse", "HEAD"), 12)

    def test_hidden_index_change_rejected(self):
        self.git("update-index", "--assume-unchanged", "runtime/include/pce/runtime.hpp")
        self.header.write_text("inline constexpr unsigned abi_version = 12; // hidden edit\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "assume-unchanged"):
            VERIFY.verify(self.root, self.revision, 12)

    def test_nested_root_and_short_identity_rejected(self):
        with self.assertRaisesRegex(ValueError, "checkout root"):
            VERIFY.verify(self.root / "runtime", self.revision, 12)
        with self.assertRaisesRegex(ValueError, "full lowercase Git commit"):
            VERIFY.verify(self.root, self.revision[:7], 12)

    def test_explicit_clean_revision_override(self):
        (self.root / "authored.txt").write_text("A different authored revision.\n", encoding="utf-8")
        self.git("add", ".")
        self.git("commit", "--quiet", "-m", "Authored development revision")
        next_revision = self.git("rev-parse", "HEAD")
        with self.assertRaisesRegex(ValueError, "revision mismatch"):
            VERIFY.verify(self.root, self.revision, 12)
        self.assertEqual(VERIFY.verify(self.root, next_revision, 12)["revision"], next_revision)

    def test_untracked_implementation_source_rejected(self):
        for directory in VERIFY.IMPLEMENTATION_TREES:
            shadow = self.root / directory / "shadow.py"
            shadow.parent.mkdir(parents=True, exist_ok=True)
            shadow.write_text("# Authored shadow implementation fixture.\n", encoding="utf-8")
            try:
                with self.subTest(directory=directory):
                    with self.assertRaisesRegex(ValueError, "untracked implementation source"):
                        VERIFY.verify(self.root, self.revision, 12)
            finally:
                shadow.unlink()

    def test_ignored_implementation_source_still_rejected(self):
        (self.root / ".git/info/exclude").write_text("runtime/hidden.hpp\n", encoding="utf-8")
        (self.root / "runtime/hidden.hpp").write_text("// Authored hidden header.\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "untracked implementation source"):
            VERIFY.verify(self.root, self.revision, 12)

    def test_only_ignored_private_and_cache_subtrees_permitted(self):
        (self.root / ".git/info/exclude").write_text("__pycache__/\n.local/\n", encoding="utf-8")
        cache = self.root / "pcerecomp/__pycache__/fixture.pyc"
        cache.parent.mkdir(parents=True)
        cache.write_bytes(bytes([0, 1, 2]))
        private = self.root / "runtime/.local/private.cpp"
        private.parent.mkdir(parents=True)
        private.write_text("// Private fixture.\n", encoding="utf-8")
        self.assertTrue(VERIFY.verify(self.root, self.revision, 12)["tracked_source_clean"])
        (self.root / ".git/info/exclude").write_text("", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "untracked implementation source"):
            VERIFY.verify(self.root, self.revision, 12)

    @unittest.skipUnless(shutil.which("cmake") and shutil.which("clang++") and shutil.which("ninja"), "CMake, Clang and Ninja required for synthetic build guard check")
    def test_build_guard_rechecks_source_without_recompiling_unchanged_outputs(self):
        selected_abi = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))["tool"]["runtime_abi"]
        self.header.write_text(f"inline constexpr unsigned abi_version = {selected_abi};\n", encoding="utf-8")
        (self.root / "CMakeLists.txt").write_text(
            "cmake_minimum_required(VERSION 3.20)\n"
            "project(authored_tool_fixture LANGUAGES CXX)\n"
            "add_library(pce-runtime STATIC runtime/src/synthetic.cpp)\n", encoding="utf-8")
        source = self.root / "runtime/src/synthetic.cpp"
        source.parent.mkdir(parents=True)
        source.write_text("int authored_fixture() { return 42; }\n", encoding="utf-8")
        self.git("add", ".")
        self.git("commit", "--quiet", "-m", "Authored consumer build fixture")
        binary = self.root / "build"

        def run(*args):
            return subprocess.run(args, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=40)

        configured = run("cmake", "-S", str(ROOT), "-B", str(binary), "-G", "Ninja",
                         "-DCMAKE_CXX_COMPILER=clang++", "-DBUILD_TESTING=OFF",
                         f"-DPCE_TOOL_ROOT={self.root}", f"-DPCE_EXPECTED_REVISION={self.git('rev-parse', 'HEAD')}")
        self.assertEqual(configured.returncode, 0, configured.stdout)
        build = ("cmake", "--build", str(binary), "--target", "pce-runtime")
        first = run(*build)
        self.assertEqual(first.returncode, 0, first.stdout)
        products = {path: path.stat().st_mtime_ns for path in (binary / "upstream").rglob("*")
                    if path.suffix in {".o", ".obj", ".a", ".lib"}}
        self.assertTrue(products)
        unchanged = run(*build)
        self.assertEqual(unchanged.returncode, 0, unchanged.stdout)
        self.assertIn("Verifying intended upstream source", unchanged.stdout)
        self.assertEqual(products, {path: path.stat().st_mtime_ns for path in products})
        source.write_text("int authored_fixture() { return 99; }\n", encoding="utf-8")
        rejected = run(*build)
        self.assertNotEqual(rejected.returncode, 0)
        self.assertIn("tracked source is dirty", rejected.stdout)
        self.assertEqual(products, {path: path.stat().st_mtime_ns for path in products})


class ManifestTests(unittest.TestCase):
    def test_published_identity_and_inputs(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        self.assertEqual(manifest["tool"]["runtime_abi"], 29)
        self.assertEqual(manifest["tool"]["revision"], "2caa1030a3c27a150ca1b628744ef25d3d4def7e")
        self.assertEqual(manifest["tool"]["source_sha256"],
                         "b963418ab63abd9e58873814a82a6a75fc68e4f2df4f852a98bc73c9d515d375")
        self.assertEqual(manifest["tool"]["source_files"], 155)
        self.assertEqual(manifest["tool"]["checkout"], ".deps/pcenginerecomp-2caa103")
        for item in manifest["inputs"].values():
            self.assertRegex(item["sha256"], r"^[0-9a-f]{64}$")
            self.assertEqual(item["access"], "read-only")

    def test_qualified_expansion_preserves_measured_and_historical_scopes(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        candidate = manifest["room135_native_expansion66"]
        self.assertEqual(candidate["revision"], "53bbeefc5a2d99076c30171cd2868404b42e5ce6")
        self.assertEqual(candidate["source_sha256"], "317daac84ef6c66bf5acaa3b8a682af04886f355a2465217f378857124b9d9b3")
        self.assertEqual(candidate["selected_qualified_revision"], "53bbeefc5a2d99076c30171cd2868404b42e5ce6")
        self.assertTrue(candidate["play_promoted"])
        self.assertEqual(candidate["fresh_witnessed_source_identities"], 71679)
        self.assertEqual(candidate["compiled_unexercised"], 14160)
        self.assertEqual(candidate["area135"]["closed_source_identities"], 525)
        self.assertEqual(manifest["previous_qualified_tool65"]["revision"], "62c706c51e3e7b8d59c235c30093cc47f95af1f3")
        self.assertEqual(candidate["planned_fresh_room_selectors"], [17, 74, 135])
        self.assertFalse(candidate["planned_full136_replay"])
        self.assertFalse(candidate["old_package_checkpoint_import"])
        self.assertFalse(candidate["initial_BRAM_asset_changed"])
        self.assertEqual(manifest["latest_toolkit_review"]["current_consumer_revision"], manifest["tool"]["revision"])
        self.assertEqual(manifest["latest_toolkit_review"]["revision"], manifest["tool"]["revision"])
        self.assertTrue(manifest["latest_toolkit_review"]["runtime_adopted"])
        self.assertFalse(manifest["previous_latest_toolkit_review73"]["runtime_adopted"])
        self.assertEqual(manifest["available_upstream_review"]["current_consumer_revision"], manifest["tool"]["revision"])
        review = manifest["available_upstream_review"]
        # Either a newer reviewed upstream is pending, or the consumer already runs the latest.
        self.assertTrue(not review["consumer_adopted"] or review["revision"] == manifest["tool"]["revision"])


    def test_history3_adoption_preserves_original_ledger(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["native_expansion70"]
        history = current["history_transport"]
        self.assertEqual(history["history_version"], 3)
        self.assertEqual(history["inherited_inputs"], 256)
        self.assertEqual(history["inputs"], history["inherited_inputs"] + history["new_inputs"])
        self.assertTrue(history["all_originals_retained"])
        self.assertTrue(history["inherited_stages_preserved"])
        self.assertFalse(history["original_raw_bytes_rewritten"])
        self.assertEqual(current["original_discovery_family"]["remaining_candidates"], 0)
        self.assertEqual(manifest["native_expansion69"]["emitted"], 87830)

    def test_new_transition_expansion_keeps_discovery_separate(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["native_expansion71"]
        self.assertEqual(manifest["native_expansion70"]["emitted"], 87842)
        self.assertEqual(current["added_original_identities"], 311)
        self.assertEqual(current["history_transport"]["inherited_inputs"], 268)
        self.assertEqual(current["history_transport"]["inputs"], 273)
        self.assertEqual(current["discovery"]["cases"], 24)
        self.assertEqual(current["discovery"]["interpreted_steps"], 40039)
        self.assertFalse(current["discovery"]["native_qualified"])
        self.assertFalse(current["discovery"]["old_cheap_work_is_fresh_milestone_work"])
        self.assertFalse(current["advisory_tools"]["code_admission"])
        self.assertEqual(current["selectors"], [43, 84, 102, 115, 124])

    def test_current_sweep_keeps_latest_analysis_separate(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["native_expansion72"]
        self.assertEqual(manifest["native_expansion71"]["emitted"], 88153)
        self.assertEqual(current["history_transport"]["inherited_inputs"], 273)
        self.assertEqual(current["discovery"]["cases"], 136)
        self.assertFalse(current["discovery"]["native_qualified"])
        self.assertFalse(current["full_matrix"])
        self.assertFalse(current["latest_toolkit_review"]["runtime_adopted"])
        self.assertEqual(current["latest_toolkit_review"]["current_consumer_revision"], manifest["previous_qualified_tool73"]["revision"])
        self.assertNotEqual(current["latest_toolkit_review"]["revision"], manifest["previous_qualified_tool73"]["revision"])

    def test_current_short_baseline_keeps_campaign_historical(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["native_expansion72"]
        self.assertEqual(current["revision"], manifest["previous_qualified_tool73"]["revision"])
        self.assertEqual(current["source_sha256"], manifest["previous_qualified_tool73"]["source_sha256"])
        self.assertEqual(current["emitted"], 88153 + current["added_original_identities"])
        self.assertGreater(current["added_original_identities"], 0)
        self.assertEqual(current["original_discovery_identities"], current["added_original_identities"])
        self.assertEqual(current["new_original_identities_unexercised"], 0)
        self.assertEqual(manifest["native_expansion68"]["emitted"], 87014)
        self.assertEqual(current["fresh_native_witnesses"] + current["compiled_unexercised"], current["emitted"])
        self.assertEqual(current["new_original_identities_freshly_witnessed"] + current["new_original_identities_unexercised"], current["added_original_identities"])
        self.assertEqual(current["new_cold_baseline_frames"], 22570)
        self.assertTrue(current["selectors"])
        self.assertEqual(len(current["selectors"]), len(set(current["selectors"])))
        self.assertEqual(current["fresh_native_steps"], current["fresh_reference_interpreted_steps"])
        self.assertEqual(current["fresh_native_interpreted_steps"], 0)
        self.assertEqual(current["fresh_native_guard_misses"], 0)
        for field in ("cross_sdk_checkpoint_import", "old_campaign_requalified", "full_matrix", "story_progression", "listening_or_hardware_qualified"):
            self.assertFalse(current[field], field)
        self.assertTrue(current["assisted"])
        self.assertTrue(current["hidden"])
        self.assertTrue(current["process_muted"])
        self.assertTrue(manifest["previous_qualified_tool67"]["story_checkpoint_historical"])
        self.assertEqual(manifest["native_expansion67"]["emitted"], 86229)


    def test_static_expansion_keeps_prior_identities_and_scopes(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["static_expansion74"]
        self.assertEqual(current["revision"], manifest["previous_qualified_tool74"]["revision"])
        self.assertEqual(current["prior_emitted"], manifest["native_expansion73"]["emitted"])
        self.assertEqual(current["lost"], 0)
        self.assertEqual(current["emitted"], current["prior_emitted"] + current["added"])
        self.assertEqual(current["emitted"], current["observed"] + current["declared_only"])
        self.assertEqual(current["fresh_native_steps"], current["fresh_reference_interpreted_steps"])
        self.assertEqual(current["fresh_native_interpreted_steps"], 0)
        self.assertEqual(current["fresh_native_guard_misses"], 0)
        self.assertFalse(current["sweep"]["native_qualified"])
        for field in ("old_routes_requalified", "cross_sdk_checkpoint_import", "story_progression", "listening_or_hardware_qualified"):
            self.assertFalse(current[field], field)
        self.assertEqual(manifest["previous_qualified_tool73"]["revision"], manifest["native_expansion73"]["revision"])


    def test_feedback_expansion_closes_sweep_gaps_without_loss(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["static_expansion75"]
        self.assertEqual(current["revision"], manifest["previous_qualified_tool75"]["revision"])
        self.assertEqual(current["prior_emitted"], manifest["static_expansion74"]["emitted"])
        self.assertEqual(current["lost"], 0)
        self.assertEqual(current["emitted"], current["prior_emitted"] + current["added"])
        self.assertEqual(current["sweep"]["interpreted_steps"], 0)
        self.assertEqual(current["sweep"]["guard_misses"], 0)
        self.assertEqual(current["fresh_native_interpreted_steps"], 0)
        self.assertEqual(current["fresh_native_steps"], current["fresh_reference_interpreted_steps"])
        for field in ("old_routes_requalified", "cross_sdk_checkpoint_import", "story_progression", "listening_or_hardware_qualified"):
            self.assertFalse(current[field], field)


    def test_profile_sweeps_close_all_gaps_without_loss(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["static_expansion76"]
        self.assertEqual(current["revision"], manifest["previous_qualified_tool76"]["revision"])
        self.assertEqual(current["prior_emitted"], manifest["static_expansion75"]["emitted"])
        self.assertEqual(current["lost"], 0)
        self.assertEqual(current["emitted"], current["prior_emitted"] + current["added"])
        self.assertEqual(current["sweep"]["cases"], 272)
        self.assertEqual(current["sweep"]["interpreted_steps"], 0)
        self.assertEqual(current["sweep"]["guard_misses"], 0)
        self.assertEqual(current["fresh_native_interpreted_steps"], 0)
        for field in ("old_routes_requalified", "cross_sdk_checkpoint_import", "story_progression", "listening_or_hardware_qualified"):
            self.assertFalse(current[field], field)


    def test_numeric_map_build_keeps_every_identity(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["numeric_map77"]
        self.assertEqual(current["revision"], manifest["previous_qualified_tool77"]["revision"])
        self.assertEqual(current["prior_emitted"], manifest["static_expansion76"]["emitted"])
        self.assertEqual(current["lost"], 0)
        self.assertEqual(current["disc_declared"] + current["history_only"], current["emitted"])
        self.assertLess(current["history_captures"], current["previous_history_captures"])
        self.assertEqual(current["sweep"]["interpreted_steps"], 0)
        self.assertEqual(current["fresh_native_interpreted_steps"], 0)


    def test_operand_live_build_never_publishes_a_regression(self):
        manifest = json.loads((ROOT / "toolchain.json").read_text(encoding="utf-8"))
        current = manifest["numeric_map78"]
        self.assertEqual(current["revision"], manifest["tool"]["revision"])
        self.assertEqual(current["lost"], 0)
        self.assertEqual(current["sweep"]["interpreted_steps"], 0)
        self.assertFalse(current["rejected_attempt"]["published"])
        self.assertGreater(current["rejected_attempt"]["sweep_interpreted"], 0)


class PublicationAuditTests(unittest.TestCase):
    def test_only_authored_paths_pass(self):
        self.assertTrue(AUDIT.allowed_path("src/module_bundle.cpp.in"))
        self.assertTrue(AUDIT.allowed_path("tests/test_synthetic.py"))
        self.assertTrue(AUDIT.allowed_path("launcher/GameAdapter.cs"))
        self.assertTrue(AUDIT.allowed_path("launcher/packages.lock.json"))
        self.assertFalse(AUDIT.allowed_path("launcher/bin/ys3.Companion.exe"))
        self.assertFalse(AUDIT.allowed_path("launcher/settings.json"))
        self.assertEqual(AUDIT.inspect_content("CLAUDE.md", b"Read the authored project instructions.\n"), [])
        for path in ("Play Ys III.cmd", "Native Files.cmd", "Clean Old Build Files.cmd"):
            with self.subTest(path=path):
                self.assertTrue(AUDIT.allowed_path(path))
        for path in (".local/route.json", "src/game.bin", "screenshots/frame.png", "src/module.json", "../README.md",
                     "Unknown.cmd", "scripts/Play Ys III.cmd", "Other.md", "docs/CLAUDE.txt", ".local/CLAUDE.md"):
            with self.subTest(path=path):
                self.assertFalse(AUDIT.allowed_path(path))

    def test_private_content_and_generated_source_rejected(self):
        personal_path = ("C:" + chr(92) + "Users" + chr(92) + "Example" + chr(92) + "private").encode()
        private_uuid = "-".join(("12345678", "1234", "1234", "1234", "123456789abc")).encode()
        generated = b"// " + b"Generated private source; regenerate from the snapshot."
        for content in (personal_path, private_uuid, generated, b"binary" + bytes([0])):
            with self.subTest(content=content):
                self.assertTrue(AUDIT.inspect_content("README.md", content))
                self.assertTrue(AUDIT.inspect_content("CLAUDE.md", content))
        self.assertEqual(AUDIT.inspect_content("README.md", b"Authored public source.\n"), [])


if __name__ == "__main__":
    unittest.main()
