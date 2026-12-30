#!/usr/bin/env python3
"""Create a deterministic SPDX 2.3 inventory of the MSYS2 build environment.

This is a build-environment inventory, not a claim that every listed package
is shipped in the application installer. A release SBOM must additionally
describe the exact packaged runtime files and their licensing.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
from datetime import datetime, timezone
from pathlib import Path


PACKAGE_LINE = re.compile(r"^([A-Za-z0-9@._+:-]+) ([^\s]+)$")
SHA1 = re.compile(r"^[0-9a-f]{40}$")


def parse_pacman_packages(text: str) -> list[tuple[str, str]]:
    packages: dict[str, str] = {}
    for number, raw_line in enumerate(text.splitlines(), start=1):
        line = raw_line.strip()
        if not line:
            continue
        match = PACKAGE_LINE.fullmatch(line)
        if not match:
            raise ValueError(f"Invalid pacman -Q line {number}: {raw_line!r}")
        name, version = match.groups()
        if name in packages:
            raise ValueError(f"Duplicate package in pacman inventory: {name}")
        packages[name] = version
    if not packages:
        raise ValueError("The pacman package inventory is empty")
    return sorted(packages.items())


def package_spdx_id(name: str) -> str:
    slug = re.sub(r"[^A-Za-z0-9.-]+", "-", name).strip("-") or "package"
    digest = hashlib.sha256(name.encode("utf-8")).hexdigest()[:10]
    return f"SPDXRef-MSYS2-{slug[:48]}-{digest}"


def build_document(
    package_text: str,
    electrocad_revision: str,
    upstream_revision: str,
    created_epoch: int,
) -> dict:
    if not SHA1.fullmatch(electrocad_revision):
        raise ValueError("ElectroCAD revision must be a full 40-character commit SHA")
    if not SHA1.fullmatch(upstream_revision):
        raise ValueError("QElectroTech revision must be a full 40-character commit SHA")

    packages = parse_pacman_packages(package_text)
    created = datetime.fromtimestamp(created_epoch, timezone.utc).strftime(
        "%Y-%m-%dT%H:%M:%SZ"
    )
    canonical_inventory = "\n".join(f"{name} {version}" for name, version in packages)
    inventory_digest = hashlib.sha256(
        (canonical_inventory + "\n" + electrocad_revision + "\n" + upstream_revision)
        .encode("utf-8")
    ).hexdigest()
    namespace = (
        "https://spdx.org/spdxdocs/electrocad-msys2-build-environment-"
        f"{electrocad_revision}-{inventory_digest}"
    )

    root_id = "SPDXRef-ElectroCAD-Windows-x64-Build"
    source_id = "SPDXRef-QElectroTech-Upstream-Source"
    spdx_packages = [
        {
            "name": "ElectroCAD Windows x64 integrated build",
            "SPDXID": root_id,
            "versionInfo": electrocad_revision,
            "downloadLocation": "NOASSERTION",
            "filesAnalyzed": False,
            "licenseConcluded": "NOASSERTION",
            "licenseDeclared": "NOASSERTION",
            "copyrightText": "NOASSERTION",
            "primaryPackagePurpose": "APPLICATION",
            "summary": (
                "CI build identity. This document inventories the MSYS2 build "
                "environment and does not assert that every listed package is shipped."
            ),
        },
        {
            "name": "QElectroTech upstream source",
            "SPDXID": source_id,
            "versionInfo": upstream_revision,
            "downloadLocation": "https://github.com/qelectrotech/qelectrotech-source-mirror",
            "filesAnalyzed": False,
            "checksums": [{"algorithm": "SHA1", "checksumValue": upstream_revision}],
            "licenseConcluded": "NOASSERTION",
            "licenseDeclared": "NOASSERTION",
            "copyrightText": "NOASSERTION",
            "primaryPackagePurpose": "SOURCE",
        },
    ]
    for name, version in packages:
        spdx_packages.append(
            {
                "name": name,
                "SPDXID": package_spdx_id(name),
                "versionInfo": version,
                "downloadLocation": "NOASSERTION",
                "filesAnalyzed": False,
                "licenseConcluded": "NOASSERTION",
                "licenseDeclared": "NOASSERTION",
                "copyrightText": "NOASSERTION",
                "primaryPackagePurpose": "OTHER",
                "summary": "Installed MSYS2 package recorded by pacman -Q.",
            }
        )

    relationships = [
        {
            "spdxElementId": "SPDXRef-DOCUMENT",
            "relationshipType": "DESCRIBES",
            "relatedSpdxElement": root_id,
        },
        {
            "spdxElementId": root_id,
            "relationshipType": "GENERATED_FROM",
            "relatedSpdxElement": source_id,
        },
    ]
    # The inventory contains every installed MSYS2 package, including tools
    # and packages that may not be shipped or directly used by ElectroCAD.
    # Do not assert package-level DEPENDS_ON relationships from this list.

    return {
        "spdxVersion": "SPDX-2.3",
        "dataLicense": "CC0-1.0",
        "SPDXID": "SPDXRef-DOCUMENT",
        "name": "ElectroCAD Windows x64 MSYS2 build environment",
        "documentNamespace": namespace,
        "creationInfo": {
            "creators": ["Tool: ElectroCAD generate_spdx_sbom.py"],
            "created": created,
            "comment": (
                "Deterministic inventory of the installed MSYS2 environment. "
                "Package license fields are NOASSERTION and require a separate "
                "license/provenance review before commercial release."
            ),
        },
        "packages": spdx_packages,
        "relationships": relationships,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packages", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--electrocad-revision", required=True)
    parser.add_argument("--upstream-revision", required=True)
    parser.add_argument("--created-epoch", required=True, type=int)
    args = parser.parse_args()

    document = build_document(
        args.packages.read_text(encoding="utf-8"),
        args.electrocad_revision,
        args.upstream_revision,
        args.created_epoch,
    )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(
        json.dumps(document, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
        newline="\n",
    )
    print(
        f"Generated SPDX 2.3 build-environment inventory: "
        f"{len(document['packages'])} packages -> {args.output}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
