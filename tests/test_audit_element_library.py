import hashlib
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ci"))
from audit_element_library import build_inventory


class AuditElementLibraryTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name) / "elements"
        (self.root / "10_electric" / "switches").mkdir(parents=True)
        (self.root / "20_graphics").mkdir()
        (self.root / "10_electric" / "switches" / "switch.elmt").write_text(
            """<?xml version="1.0" encoding="UTF-8"?>
<element>
  <names><name lang="en">Switch</name><name lang="pt">Interruptor</name></names>
  <informations><author>QET contributor</author><license>CC-BY-3.0</license></informations>
  <terminals>
    <terminal uuid="{11111111-1111-4111-8111-111111111111}" x="0" y="0"/>
    <terminal uuid="{22222222-2222-4222-8222-222222222222}" x="10" y="0"/>
  </terminals>
</element>
""",
            encoding="utf-8",
        )
        (self.root / "20_graphics" / "broken.elmt").write_text(
            "<element><terminal></element>", encoding="utf-8"
        )
        self.license = Path(self.temp.name) / "ELEMENTS.LICENSE"
        self.license.write_text("collection license fixture", encoding="utf-8")

    def test_inventory_is_sorted_and_records_hashes_and_metadata(self):
        result = build_inventory(self.root, "a" * 40, self.license)
        self.assertEqual(result["summary"]["element_count"], 2)
        self.assertEqual(result["summary"]["xml_valid_count"], 1)
        self.assertEqual(result["summary"]["xml_parse_error_count"], 1)
        first = result["elements"][0]
        self.assertEqual(first["path"], "10_electric/switches/switch.elmt")
        self.assertEqual(first["sha256"], hashlib.sha256(
            (self.root / first["path"]).read_bytes()
        ).hexdigest())
        self.assertEqual(first["terminal_count"], 2)
        self.assertEqual(first["terminal_uuid_audit"]["valid_unique_count"], 2)
        self.assertEqual(first["terminal_uuid_audit"]["issues"], [])
        self.assertEqual(first["terminal_uuids"], ["{11111111-1111-4111-8111-111111111111}", "{22222222-2222-4222-8222-222222222222}"])
        self.assertEqual(first["author_metadata"], "QET contributor")
        self.assertEqual(first["license_metadata"], "CC-BY-3.0")
        self.assertEqual(
            [item["language"] for item in first["names"]],
            ["en", "pt"],
        )
        self.assertEqual(result["elements"][1]["xml_status"], "parse_error")

    def test_inventory_is_deterministic_and_does_not_claim_iec_or_license_approval(self):
        first = build_inventory(self.root, "a" * 40, self.license)
        second = build_inventory(self.root, "a" * 40, self.license)
        self.assertEqual(
            json.dumps(first, sort_keys=True),
            json.dumps(second, sort_keys=True),
        )
        self.assertEqual(first["assessment"]["iec_conformity"], "not_assessed")
        self.assertEqual(
            first["assessment"]["redistribution_approval"],
            "not_assessed_per_element",
        )
        self.assertEqual(
            first["elements"][0]["license_expression"],
            "NOASSERTION",
        )
        self.assertEqual(
            first["source"]["collection_license"]["sha256"],
            hashlib.sha256(self.license.read_bytes()).hexdigest(),
        )

    def test_inventory_reports_missing_malformed_and_duplicate_terminal_uuids(self):
        path = self.root / "10_electric" / "switches" / "switch.elmt"
        path.write_text(
            """<element><terminals>
              <terminal uuid="{11111111-1111-4111-8111-111111111111}" x="0" y="0"/>
              <terminal uuid="{11111111-1111-4111-8111-111111111111}" x="10" y="0"/>
              <terminal uuid="not-a-uuid" x="20" y="0"/>
              <terminal x="30" y="0"/>
            </terminals></element>""",
            encoding="utf-8",
        )
        result = build_inventory(self.root, "a" * 40, self.license)
        record = result["elements"][0]
        audit = record["terminal_uuid_audit"]
        self.assertEqual(audit["duplicate_count"], 1)
        self.assertEqual(audit["malformed_count"], 1)
        self.assertEqual(audit["missing_count"], 1)
        self.assertEqual([item["status"] for item in audit["issues"]],
                         ["duplicate", "malformed", "missing"])
        self.assertEqual(result["summary"]["terminal_uuid_duplicate_count"], 1)
        self.assertEqual(result["summary"]["terminal_uuid_malformed_count"], 1)
        self.assertEqual(result["summary"]["terminal_uuid_missing_count"], 1)

    def test_external_catalogue_is_reference_only_and_not_redistributable(self):
        result = build_inventory(self.root, "a" * 40, self.license)
        references = result["external_references"]
        self.assertEqual(len(references), 1)
        reference = references[0]
        self.assertEqual(reference["id"], "siemens-capital-x-iec-symbols")
        self.assertEqual(
            reference["uri"],
            "https://symbols.radicasoftware.com/225/iec-symbols",
        )
        self.assertEqual(reference["redistribution_permission"], "not_verified")
        self.assertFalse(reference["assets_included"])
        self.assertEqual(reference["iec_conformity_of_copied_assets"], "not_assessed")

    def test_rejects_missing_root_and_empty_collection(self):
        with self.assertRaises(ValueError):
            build_inventory(Path(self.temp.name) / "missing", "a" * 40)
        empty = Path(self.temp.name) / "empty"
        empty.mkdir()
        with self.assertRaises(ValueError):
            build_inventory(empty, "a" * 40)


if __name__ == "__main__":
    unittest.main()
