import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ci"))
from generate_spdx_sbom import build_document, parse_pacman_packages


class GenerateSpdxSbomTests(unittest.TestCase):
    def test_package_inventory_is_sorted_and_preserves_versions(self):
        self.assertEqual(
            parse_pacman_packages("zlib 1.3-1\n\ncmake 3.30-2\n"),
            [("cmake", "3.30-2"), ("zlib", "1.3-1")],
        )

    def test_rejects_malformed_and_duplicate_inventory(self):
        with self.assertRaises(ValueError):
            parse_pacman_packages("cmake 3.30-2 extra")
        with self.assertRaises(ValueError):
            parse_pacman_packages("cmake 3.30-2\ncmake 3.31-1")
        with self.assertRaises(ValueError):
            parse_pacman_packages("")

    def test_spdx_document_is_deterministic_and_contains_exact_versions(self):
        inventory = "zlib 1.3-1\ncmake 3.30-2\n"
        args = (
            inventory,
            "a" * 40,
            "b" * 40,
            1_767_000_000,
        )
        first = build_document(*args)
        second = build_document(*args)
        self.assertEqual(first, second)
        self.assertEqual(first["spdxVersion"], "SPDX-2.3")
        self.assertEqual(first["packages"][2]["name"], "cmake")
        self.assertEqual(first["packages"][2]["versionInfo"], "3.30-2")
        self.assertEqual(first["packages"][3]["name"], "zlib")
        self.assertTrue(first["documentNamespace"].startswith("https://spdx.org/"))
        reversed_inventory = build_document(
            "cmake 3.30-2\\nzlib 1.3-1\\n",
            "a" * 40,
            "b" * 40,
            1_767_000_000,
        )
        self.assertEqual(first["documentNamespace"], reversed_inventory["documentNamespace"])
        relationships = first["relationships"]
        self.assertTrue(any(r["relationshipType"] == "DEPENDS_ON" for r in relationships))
        self.assertFalse(any(r["relationshipType"] == "CONTAINS" for r in relationships))

    def test_rejects_non_full_source_revisions(self):
        with self.assertRaises(ValueError):
            build_document("cmake 3.30-2", "main", "b" * 40, 1_767_000_000)


if __name__ == "__main__":
    unittest.main()
