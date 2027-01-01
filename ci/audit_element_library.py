#!/usr/bin/env python3
"""Build a deterministic, non-normative inventory of a pinned QET element tree.

The report records file hashes and inspectable XML metadata. It does not infer
IEC conformity, redistribution permission for individual elements, or technical
approval from directory names or the collection-level license.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import xml.etree.ElementTree as ET
import uuid
from pathlib import Path


def local_name(tag: str) -> str:
    return tag.rsplit("}", 1)[-1].lower()


def first_text(root: ET.Element, wanted: set[str]) -> str | None:
    for node in root.iter():
        if local_name(node.tag) in wanted:
            value = " ".join("".join(node.itertext()).split())
            if value:
                return value
    return None


def inspect_element(path: Path, root: Path) -> dict:
    relative = path.relative_to(root).as_posix()
    raw = path.read_bytes()
    record = {
        "path": relative,
        "sha256": hashlib.sha256(raw).hexdigest(),
        "category": relative.split("/", 1)[0] if "/" in relative else ".",
        "review_status": "draft",
        "source": "QElectroTech upstream elements collection",
        "license_expression": "NOASSERTION",
        "names": [],
        "terminal_count": 0,
        "terminal_uuids": [],
        "author_metadata": None,
        "license_metadata": None,
        "xml_status": "valid",
    }
    try:
        tree = ET.fromstring(raw)
    except ET.ParseError as error:
        record["xml_status"] = "parse_error"
        record["parse_error"] = str(error)
        return record

    names = []
    for node in tree.iter():
        if local_name(node.tag) != "name":
            continue
        value = " ".join("".join(node.itertext()).split())
        if not value:
            continue
        language = node.attrib.get("lang") or node.attrib.get("{http://www.w3.org/XML/1998/namespace}lang") or "unspecified"
        names.append({"language": language, "value": value})
    record["names"] = sorted(names, key=lambda item: (item["language"], item["value"]))

    terminals = [node for node in tree.iter() if local_name(node.tag) == "terminal"]
    record["terminal_count"] = len(terminals)
    record["terminal_uuids"] = sorted(
        value for node in terminals
        if (value := (node.attrib.get("uuid") or "").strip())
    )
    seen_terminal_uuids: set[str] = set()
    terminal_uuid_issues = []
    for index, node in enumerate(terminals):
        value = (node.attrib.get("uuid") or "").strip()
        if not value:
            terminal_uuid_issues.append({"index": index, "status": "missing"})
            continue
        try:
            canonical_uuid = str(uuid.UUID(value.strip("{}"))).lower()
        except (ValueError, AttributeError):
            terminal_uuid_issues.append({"index": index, "status": "malformed", "value": value})
            continue
        if canonical_uuid in seen_terminal_uuids:
            terminal_uuid_issues.append({"index": index, "status": "duplicate", "value": value})
        else:
            seen_terminal_uuids.add(canonical_uuid)
    record["terminal_uuid_audit"] = {
        "valid_unique_count": len(seen_terminal_uuids),
        "missing_count": sum(item["status"] == "missing" for item in terminal_uuid_issues),
        "malformed_count": sum(item["status"] == "malformed" for item in terminal_uuid_issues),
        "duplicate_count": sum(item["status"] == "duplicate" for item in terminal_uuid_issues),
        "issues": terminal_uuid_issues,
    }
    record["author_metadata"] = first_text(tree, {"author"})
    record["license_metadata"] = first_text(tree, {"license"})
    return record


def build_inventory(elements_root: Path, source_revision: str, collection_license: Path | None = None) -> dict:
    root = elements_root.resolve()
    if not root.is_dir():
        raise ValueError(f"Elements root is not a directory: {root}")
    files = sorted(
        (path for path in root.rglob("*.elmt") if path.is_file()),
        key=lambda path: path.relative_to(root).as_posix(),
    )
    if not files:
        raise ValueError(f"No .elmt files found under: {root}")

    records = [inspect_element(path, root) for path in files]
    license_record = None
    if collection_license is not None:
        license_path = collection_license.resolve()
        if not license_path.is_file():
            raise ValueError(f"Collection license file does not exist: {license_path}")
        license_record = {
            "file_name": license_path.name,
            "sha256": hashlib.sha256(license_path.read_bytes()).hexdigest(),
            "scope": "collection-level; does not replace per-element review",
        }

    return {
        "schema_version": 1,
        "source": {
            "repository": "https://github.com/qelectrotech/qelectrotech-elements",
            "commit": source_revision,
            "collection_license": license_record,
        },
        "external_references": [
            {
                "id": "siemens-capital-x-iec-symbols",
                "name": "IEC Symbols — Capital X Panel Designer",
                "publisher": "Capital X Panel Designer / Siemens",
                "uri": "https://symbols.radicasoftware.com/225/iec-symbols",
                "reference_type": "technical_and_visual_catalogue",
                "purpose": "Compare symbol families, terminology and visual conventions; identify gaps for original ElectroCAD symbols.",
                "redistribution_permission": "not_verified",
                "assets_included": False,
                "iec_conformity_of_copied_assets": "not_assessed",
            }
        ],
        "assessment": {
            "iec_conformity": "not_assessed",
            "redistribution_approval": "not_assessed_per_element",
            "warning": (
                "Inventory metadata is not evidence of IEC conformity or "
                "individual redistribution permission."
            ),
        },
        "summary": {
            "element_count": len(records),
            "xml_valid_count": sum(item["xml_status"] == "valid" for item in records),
            "xml_parse_error_count": sum(item["xml_status"] == "parse_error" for item in records),
            "terminal_count": sum(item["terminal_count"] for item in records),
            "terminal_uuid_missing_count": sum(item.get("terminal_uuid_audit", {}).get("missing_count", 0) for item in records),
            "terminal_uuid_malformed_count": sum(item.get("terminal_uuid_audit", {}).get("malformed_count", 0) for item in records),
            "terminal_uuid_duplicate_count": sum(item.get("terminal_uuid_audit", {}).get("duplicate_count", 0) for item in records),
        },
        "elements": records,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--source-revision", required=True)
    parser.add_argument("--collection-license", type=Path)
    args = parser.parse_args()
    inventory = build_inventory(args.root, args.source_revision, args.collection_license)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(
        json.dumps(inventory, ensure_ascii=False, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
        newline="\n",
    )
    summary = inventory["summary"]
    print(
        f"Inventoried {summary['element_count']} QET elements; "
        f"{summary['xml_parse_error_count']} XML parse errors; "
        f"{summary['terminal_count']} terminals."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
