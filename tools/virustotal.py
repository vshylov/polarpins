"""Asks VirusTotal what antivirus programs say about files, by their SHA-256, and prints what
it answered.

    python tools/virustotal.py lookup FOLDER FILE|NAME=SHA256 ...
    python tools/virustotal.py fetch SHA256 FOLDER
    python tools/virustotal.py verdicts REPORT.json ...
    python tools/virustotal.py summary FOLDER
    python tools/virustotal.py behaviour FOLDER
    python tools/virustotal.py members ARCHIVE.zip

lookup     asks for each file, saves the report as FOLDER/NAME.json and prints the verdicts in
           short. Of a file on this computer only the SHA-256 is sent. Ask about the files of
           a release as they were downloaded: a file that was built here has another hash.
           Fails if a file is not known, or was never analyzed by itself.
fetch      saves all that VirusTotal has about one file: file.json, and what its sandboxes saw
           in behaviour_summary.json, behaviours.json and mitre.json.
verdicts   prints the engines that found something, from reports that lookup or fetch saved.
summary    prints what matters of FOLDER/file.json.
behaviour  prints what the sandboxes saw, from the files that fetch saved.
members    lists the files of a zip archive with their SHA-256, without unpacking it: the
           program inside the portable copy is a file of its own to VirusTotal.

Nothing is uploaded: every request is about a file that VirusTotal already has, and one that it
has never seen is reported as NotFoundError. To have a file analyzed, the owner uploads it at
virustotal.com. That makes a public record of the file and shares it with the vendors of the
antivirus programs, so it is only for files that are public already.

The key is read from the environment variable VIRUSTOTAL_API_KEY and is never printed. A public
key has four requests a minute: over that, the script waits a minute and asks again. The files of
a release are not signed, so some engines that learn from many files take them for a threat, and
which ones changes from file to file: docs/tried.md, "The files of a release, which are not
signed", says what was seen. The reports are texts of VirusTotal: keep them in out, not in the
repository.
"""
import hashlib
import json
import os
import re
import sys
import time
import urllib.error
import urllib.request
import zipfile
from datetime import datetime, timezone
from pathlib import Path

API = "https://www.virustotal.com/api/v3"
KEY_VARIABLE = "VIRUSTOTAL_API_KEY"
SHA256 = re.compile(r"[0-9a-fA-F]{64}")
OVER_THE_QUOTA = "QuotaExceededError"
ATTEMPTS = 3
ENDPOINTS = {
    "file": "/files/{id}",
    "behaviour_summary": "/files/{id}/behaviour_summary",
    "behaviours": "/files/{id}/behaviours?limit=40",
    "mitre": "/files/{id}/behaviour_mitre_trees",
}
FOUND = ("malicious", "suspicious")
# The parts of a report that are printed as they are, as far as they go.
PARTS_OF_VERDICTS = (
    "sandbox_verdicts", "sigma_analysis_results", "sigma_analysis_stats",
    "crowdsourced_yara_results", "crowdsourced_ids_results", "crowdsourced_ai_results",
    "signature_info", "detectiteasy", "packers", "bundle_info")
PARTS_OF_SUMMARY = (
    "sandbox_verdicts", "sigma_analysis_summary", "sigma_analysis_stats",
    "sigma_analysis_results", "crowdsourced_yara_results", "crowdsourced_ids_results",
    "crowdsourced_ids_stats", "crowdsourced_ai_results", "signature_info", "detectiteasy",
    "packers", "trid", "threat_severity", "malware_config", "known_distributors", "bundle_info")
# The lists of the sandboxes that are worth more lines than the others.
LONG_LISTS = {
    "signature_matches", "mitre_attack_techniques", "tags", "processes_tree",
    "processes_created", "command_executions", "files_written", "files_dropped",
    "files_deleted", "registry_keys_set", "registry_keys_deleted", "dns_lookups", "ip_traffic",
    "http_conversations", "mutexes_created", "calls_highlighted", "text_highlighted",
    "services_started", "processes_injected", "ids_alerts", "sigma_analysis_results"}


class Refused(Exception):
    """VirusTotal did not answer with what was asked for."""

    def __init__(self, code, message):
        super().__init__(f"{code}: {message}")
        self.code = code


def key_of_environment():
    key = os.environ.get(KEY_VARIABLE)
    if not key:
        sys.exit(f"{KEY_VARIABLE} is not set")
    return key


def refusal(error):
    """Why VirusTotal refused, as its answer says it."""
    try:
        said = json.load(error).get("error", {})
    except ValueError:
        said = {}
    return Refused(said.get("code", f"HTTP {error.code}"), said.get("message", error.reason))


def ask(key, path):
    """What VirusTotal answers to one request. Over the quota, it is asked again in a minute."""
    request = urllib.request.Request(
        API + path, headers={"x-apikey": key, "accept": "application/json"})
    for attempt in range(ATTEMPTS):
        try:
            with urllib.request.urlopen(request, timeout=60) as answer:
                return json.load(answer)
        except urllib.error.HTTPError as error:
            refused = refusal(error)
        if refused.code != OVER_THE_QUOTA or attempt + 1 == ATTEMPTS:
            raise refused
        print("over the quota, waiting a minute", flush=True)
        time.sleep(61)
    raise Refused(OVER_THE_QUOTA, "asked too often")


def save(data, target):
    target.write_text(json.dumps(data, indent=1, ensure_ascii=False), encoding="utf-8")


def attributes_of(report):
    return json.loads(Path(report).read_text(encoding="utf-8"))["data"]["attributes"]


def when(seconds):
    if not seconds:
        return "-"
    return datetime.fromtimestamp(seconds, timezone.utc).strftime("%Y-%m-%d %H:%M:%S UTC")


def short(value, limit=200):
    text = value if isinstance(value, str) else json.dumps(value, ensure_ascii=False)
    return text if len(text) <= limit else text[:limit] + " ..."


def name_and_hash(argument):
    """A file of this computer, or a name and a SHA-256 with = between them."""
    name, _, sha256 = argument.rpartition("=")
    if name and SHA256.fullmatch(sha256):
        return name, sha256.lower()
    file = Path(argument)
    if not file.is_file():
        sys.exit(f"{argument} is neither a file nor NAME=SHA256")
    return file.name, hashlib.sha256(file.read_bytes()).hexdigest()


def by_category(attributes):
    """The engines and what each one said, by the category of its answer."""
    categories = {}
    for engine, result in attributes.get("last_analysis_results", {}).items():
        categories.setdefault(result["category"], []).append((engine, result))
    return sorted(categories.items())


def print_sections(pe, more):
    for section in pe.get("sections", []):
        line = f"   {section.get('name'):<8} raw={section.get('raw_size'):>8} "
        if more:
            line += f"virtual={section.get('virtual_size'):>8} "
        line += f"entropy={section.get('entropy')}"
        if more:
            line += f" flags={section.get('flags')} chi2={section.get('chi2')}"
        print(line)


# --- lookup and fetch ------------------------------------------------------------------------

def lookup(arguments):
    if len(arguments) < 2:
        sys.exit("usage: virustotal.py lookup FOLDER FILE|NAME=SHA256 ...")
    folder = Path(arguments[0])
    files = [name_and_hash(argument) for argument in arguments[1:]]
    # As Windows compares the names of files.
    names = [name.lower() for name, _ in files]
    twice = sorted({name for name in names if names.count(name) > 1})
    if twice:
        # Their reports would have one name, too.
        sys.exit(f"more than one file is called {', '.join(twice)}: give them as NAME=SHA256")
    key = key_of_environment()
    folder.mkdir(parents=True, exist_ok=True)
    unknown = 0
    for name, sha256 in files:
        try:
            data = ask(key, f"/files/{sha256}")
        except Refused as refused:
            print(f"{name}: {refused.code}")
            unknown += 1
            continue
        save(data, folder / f"{name}.json")
        attributes = data["data"]["attributes"]
        if not attributes.get("last_analysis_date"):
            # As the program inside an archive that was uploaded: no engine has looked at it.
            print(f"{name}: known, but never analyzed by itself")
            unknown += 1
            continue
        hits = {engine: result["result"]
                for engine, result in attributes.get("last_analysis_results", {}).items()
                if result["category"] in FOUND}
        signature = attributes.get("signature_info", {})
        print(f"{name}: {attributes.get('last_analysis_stats')}")
        print(f"   analyzed {when(attributes.get('last_analysis_date'))}, submitted "
              f"{attributes.get('times_submitted')} times, tags {attributes.get('tags')}")
        print(f"   signers: {signature.get('signers')}; verified: {signature.get('verified')}")
        print(f"   hits: {hits}")
    return 1 if unknown else 0


def fetch(arguments):
    if len(arguments) != 2 or not SHA256.fullmatch(arguments[0]):
        sys.exit("usage: virustotal.py fetch SHA256 FOLDER")
    sha256, folder = arguments[0].lower(), Path(arguments[1])
    key = key_of_environment()
    folder.mkdir(parents=True, exist_ok=True)
    refused_all = True
    for name, path in ENDPOINTS.items():
        target = folder / f"{name}.json"
        try:
            save(ask(key, path.format(id=sha256)), target)
        except Refused as refused:
            print(f"{name}: {refused}")
            continue
        refused_all = False
        print(f"{name}: saved, {target.stat().st_size} bytes")
    return 1 if refused_all else 0


# --- what is printed of the saved reports ----------------------------------------------------

def verdicts(arguments):
    if not arguments:
        sys.exit("usage: virustotal.py verdicts REPORT.json ...")
    for argument in arguments:
        attributes = attributes_of(argument)
        print(f"== {attributes.get('meaningful_name')}  ({attributes.get('size')} bytes, "
              f"{attributes.get('type_description')})")
        # A file inside an archive can be known without an analysis of its own.
        print("stats:", attributes.get("last_analysis_stats"))
        print(f"analyzed: {when(attributes.get('last_analysis_date'))}, submitted "
              f"{attributes.get('times_submitted')} times")
        print("tags:", attributes.get("tags"))
        print("threat label:", json.dumps(attributes.get("popular_threat_classification")))
        print_found(attributes)
        for part in PARTS_OF_VERDICTS:
            if part in attributes:
                print(f"-- {part}: {json.dumps(attributes[part], ensure_ascii=False)[:1800]}")
        print_program_in_short(attributes.get("pe_info"))
        print("keys:", ", ".join(sorted(attributes)))
        print()
    return 0


def print_found(attributes):
    """The engines that said something of the file."""
    for category, engines in by_category(attributes):
        if category == "undetected":
            continue
        for engine, result in sorted(engines):
            print(f"   {category}: {engine}: {result.get('result')!r} "
                  f"version={result.get('engine_version')} "
                  f"update={result.get('engine_update')}")


def print_program_in_short(pe):
    if not pe:
        return
    print("-- sections:")
    print_sections(pe, more=False)
    print("-- overlay:", json.dumps(pe.get("overlay")))
    print("-- imports:", ", ".join(
        f"{library.get('library_name')}({len(library.get('imported_functions', []))})"
        for library in pe.get("import_list", [])))


def print_engines(attributes):
    print("\n== Engines by category")
    for category, engines in by_category(attributes):
        print(f"-- {category}: {len(engines)}")
        if category in ("undetected", "harmless"):
            print("   " + ", ".join(sorted(name for name, _ in engines)))
            continue
        for name, result in sorted(engines):
            print(f"   {name}: result={result.get('result')!r} method={result.get('method')} "
                  f"version={result.get('engine_version')} update={result.get('engine_update')}")


def print_program(pe):
    """What the report says of the file as a program of Windows."""
    print("\n== PE")
    for part in ("timestamp", "machine_type", "entry_point", "imphash", "rich_pe_header_hash",
                 "compiler_product_versions", "overlay", "debug"):
        if part in pe:
            value = when(pe[part]) if part == "timestamp" else pe[part]
            print(f"{part}: {json.dumps(value, ensure_ascii=False)[:1500]}")
    print("sections:")
    print_sections(pe, more=True)
    print("imports:")
    for library in pe.get("import_list", []):
        print(f"   {library.get('library_name')}: {len(library.get('imported_functions', []))}")
    print("resource types:", pe.get("resource_types"))
    print("resource langs:", pe.get("resource_langs"))
    largest = sorted(pe.get("resource_details", []),
                     key=lambda resource: -resource.get("filesize", 0))[:12]
    for resource in largest:
        print(f"   {resource.get('type')} {resource.get('lang')} size={resource.get('filesize')} "
              f"entropy={resource.get('entropy')} filetype={resource.get('filetype')}")


def summary(arguments):
    if len(arguments) != 1:
        sys.exit("usage: virustotal.py summary FOLDER")
    attributes = attributes_of(Path(arguments[0]) / "file.json")
    print("== File")
    for part in ("meaningful_name", "names", "size", "type_description", "type_tags", "tags",
                 "magic", "reputation", "total_votes", "times_submitted", "unique_sources"):
        print(f"{part}: {attributes.get(part)}")
    for part in ("first_submission_date", "last_submission_date", "last_analysis_date",
                 "creation_date", "first_seen_itw_date"):
        print(f"{part}: {when(attributes.get(part))}")
    print("\n== Keys of the report")
    print(", ".join(sorted(attributes)))
    print("\n== Stats")
    print(attributes.get("last_analysis_stats"))
    print("popular_threat_classification:",
          json.dumps(attributes.get("popular_threat_classification"), ensure_ascii=False))
    print_engines(attributes)
    for part in PARTS_OF_SUMMARY:
        if part in attributes:
            print(f"\n== {part}")
            print(json.dumps(attributes[part], indent=1, ensure_ascii=False)[:6000])
    print_program(attributes.get("pe_info", {}))
    return 0


def print_sandbox(attributes):
    print(f"\n-- {attributes.get('sandbox_name')}  keys: {', '.join(sorted(attributes))}")
    said = ("verdicts", "verdict_confidence", "verdict_labels", "tags")
    for part in said + ("has_html_report", "has_pcap", "has_evtx", "has_memdump"):
        if part in attributes:
            print(f"   {part}: {attributes[part]}")
    for part, values in sorted(attributes.items()):
        if isinstance(values, list) and part not in said:
            print(f"   {part}: {len(values)}")


def behaviour(arguments):
    if len(arguments) != 1:
        sys.exit("usage: virustotal.py behaviour FOLDER")
    folder = Path(arguments[0])
    reports = json.loads((folder / "behaviours.json").read_text(encoding="utf-8")).get("data", [])
    print(f"== Sandboxes: {len(reports)}")
    for report in reports:
        print_sandbox(report["attributes"])

    seen = json.loads((folder / "behaviour_summary.json").read_text(encoding="utf-8"))["data"]
    print("\n== Summary of all sandboxes")
    for part, values in sorted(seen.items()):
        if not isinstance(values, list):
            print(f"\n-- {part}: {short(values, 600)}")
            continue
        print(f"\n-- {part}: {len(values)}")
        limit = 60 if part in LONG_LISTS else 12
        for value in values[:limit]:
            print("   " + short(value, 420))
        if len(values) > limit:
            print(f"   ... and {len(values) - limit} more")
    return 0


def members(arguments):
    if len(arguments) != 1:
        sys.exit("usage: virustotal.py members ARCHIVE.zip")
    with zipfile.ZipFile(arguments[0]) as archive:
        for member in archive.infolist():
            if member.is_dir():
                print(f"{'(folder)':<64}  {0:>9}  {member.filename}")
                continue
            digest = hashlib.sha256(archive.read(member)).hexdigest()
            print(f"{digest}  {member.file_size:>9}  {member.filename}")
    return 0


COMMANDS = {
    "lookup": lookup, "fetch": fetch, "verdicts": verdicts, "summary": summary,
    "behaviour": behaviour, "members": members,
}


def main():
    # The reports have names and texts in many scripts, and a console of Windows may have another
    # encoding.
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    if len(sys.argv) < 2 or sys.argv[1] not in COMMANDS:
        sys.exit(__doc__.strip())
    return COMMANDS[sys.argv[1]](sys.argv[2:])


if __name__ == "__main__":
    sys.exit(main())
