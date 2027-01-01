"""Writes the texts of the buttons of Inno Setup in each language of the installer as JSON.

tools/setup_in_sandbox.ps1 runs this: the session in the sandbox finds a button of Setup by its
text, and the texts are in the language files of Inno Setup, not in this repository.

    python tools/setup_shots/isl_texts.py packaging/windows/polarpins.iss INNO_SETUP_FOLDER OUT.json
"""
import json
import pathlib
import re
import sys

KEYS = ["ButtonBack", "ButtonNext", "ButtonInstall", "ButtonCancel", "ButtonFinish",
        "ButtonOK", "ButtonYes", "ButtonNo"]


def read_isl(path):
    text = path.read_bytes().decode("utf-8-sig")
    section = None
    values = {}
    for line in text.splitlines():
        line = line.strip()
        if line.startswith("["):
            section = line
            continue
        if section != "[Messages]" or "=" not in line or line.startswith(";"):
            continue
        key, value = line.split("=", 1)
        if key in KEYS:
            values[key] = value.replace("&", "").strip()
    return values


def main():
    iss, inno, out = (pathlib.Path(arg) for arg in sys.argv[1:4])
    languages = {}
    for line in iss.read_text(encoding="utf-8-sig").splitlines():
        match = re.match(r'Name: "([^"]+)"; MessagesFile: "compiler:(.+)"', line)
        if match:
            languages[match.group(1)] = read_isl(inno / match.group(2))
    out.write_text(json.dumps(languages, ensure_ascii=False, indent=1), encoding="utf-8")
    print(", ".join(f"{name}: {len(values)}" for name, values in languages.items()))


if __name__ == "__main__":
    main()
