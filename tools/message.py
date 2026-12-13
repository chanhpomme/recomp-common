#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#
# The maintainer's messages to the players, in every port's launcher (launcher/src/messages.h). They are one file,
# messages.json, alone on this repository's branch `messages`: a commit there is all it takes, no release. A launcher
# reads it when it opens (GitHub may serve the old file for about five minutes). Needs the GitHub CLI, signed in.
#
#   tools/message.py list
#   tools/message.py add --title "Online play is down tonight" --text "Back by 9 pm Central." [options]
#       --id ID              its own name (made from the date and the title when not given)
#       --link URL [--button "Read more"]
#       --for cps2recomp,spelunkomp            only those ports (their repository's name); every port when not given
#       --platforms windows-x64,android        macos, linux-x86_64, linux-arm64, windows-x64, android
#       --below 2.7.0        only versions older than this
#       --until 2026-12-31   the last day it is shown
#       --es-title, --es-text, --es-button, --pt-title, --pt-text, --pt-button        in Spanish, in Brazilian Portuguese
#   tools/message.py remove ID
#
# add and remove show what they will publish and ask first (--yes: don't ask). The file is public, its history too.
# An id dismissed for good stays dismissed: to say something new, add a new message rather than reuse an id.
import argparse
import base64
import datetime
import json
import os
import re
import subprocess
import sys

REPO = os.environ.get("RECOMP_MESSAGES_REPO", "tmcleroy/recomp-common")
BRANCH = os.environ.get("RECOMP_MESSAGES_BRANCH", "messages")  # (another, to try this script)
FILE = "messages.json"
PLATFORMS = ("macos", "linux-x86_64", "linux-arm64", "windows-x64", "android")


def api(path, method="GET", body=None, missing_ok=False):
    command = ["gh", "api", f"repos/{REPO}/{path}", "--method", method]
    if body is not None:
        command += ["--input", "-"]
    done = subprocess.run(command, input=None if body is None else json.dumps(body), capture_output=True, text=True)
    if done.returncode:
        if missing_ok and "HTTP 404" in done.stderr:
            return None
        sys.exit(f"message.py: {done.stderr.strip() or done.stdout.strip()}")
    return json.loads(done.stdout)


def read():
    """The file, and its blob's sha (None: no branch yet)."""
    found = api(f"contents/{FILE}?ref={BRANCH}", missing_ok=True)
    if not found:
        return {"messages": []}, None
    return json.loads(base64.b64decode(found["content"])), found["sha"]


def write(data, sha, what):
    text = json.dumps(data, indent=2, ensure_ascii=False) + "\n"
    if sha:
        # (the sha: refused if someone else changed the file since it was read)
        api(f"contents/{FILE}", "PUT", {"message": what, "branch": BRANCH, "sha": sha, "content": base64.b64encode(text.encode()).decode()})
        return
    # The first message: the branch, of this file alone
    tree = api("git/trees", "POST", {"tree": [{"path": FILE, "mode": "100644", "type": "blob", "content": text}]})
    commit = api("git/commits", "POST", {"message": what, "tree": tree["sha"], "parents": []})
    api("git/refs", "POST", {"ref": f"refs/heads/{BRANCH}", "sha": commit["sha"]})


def show(message):
    print(json.dumps(message, indent=2, ensure_ascii=False))


def confirm(args, question):
    if not args.yes and input(f"{question} [y/N] ").strip().lower() not in ("y", "yes"):
        sys.exit("Nothing changed.")


def names(text):
    return [name.strip() for name in text.split(",") if name.strip()]


def build(args):
    today = datetime.date.today().isoformat()
    slug = re.sub(r"[^a-z0-9]+", "-", args.title.lower()).strip("-")[:40].strip("-")
    message = {"id": args.id or f"{today}-{slug}".rstrip("-"), "title": args.title, "text": args.text}
    if args.link:
        message["link"] = args.link
    if args.button:
        message["button"] = args.button
    if args.ports:
        message["for"] = names(args.ports)
    if args.platforms:
        message["platforms"] = names(args.platforms)
    if args.below:
        message["below"] = args.below
    if args.until:
        message["until"] = args.until
    for code, key in (("es", "es"), ("pt-BR", "pt")):
        words = {part: getattr(args, f"{key}_{part}") for part in ("title", "text", "button") if getattr(args, f"{key}_{part}")}
        if words:
            message[code] = words

    # (what the launcher leaves a message out for, and what would cover too much of its page)
    wrong = []
    if not re.fullmatch(r"[A-Za-z0-9._-]{1,64}", message["id"]):
        wrong.append("an id is 1 to 64 letters, digits, - _ and .")
    for words in [message] + [message[code] for code in ("es", "pt-BR") if code in message]:
        if len(words.get("title", "").encode()) > 100 or len(words.get("text", "").encode()) > 400 or len(words.get("button", "").encode()) > 24:
            wrong.append("too long (title 100, text 400, button 24)")
    if not args.title.strip():
        wrong.append("a message needs a title")
    if args.link and not args.link.startswith("https://"):
        wrong.append("a link starts with https://")
    if args.button and not args.link:
        wrong.append("--button needs --link")
    if unknown := [name for name in message.get("platforms", []) if name not in PLATFORMS]:
        wrong.append(f"no such platform: {', '.join(unknown)} (there are {', '.join(PLATFORMS)})")
    if args.until:
        try:
            if datetime.date.fromisoformat(args.until).isoformat() != args.until:
                raise ValueError
        except ValueError:
            wrong.append("--until is a date, YYYY-MM-DD")
        else:
            if args.until < today:
                wrong.append("--until has passed")
    if args.below and not re.fullmatch(r"\d+(\.\d+)*(-[0-9A-Za-z.]+)?", args.below):
        wrong.append("--below is a version, 2.7.0")
    if wrong:
        sys.exit("message.py: " + "\nmessage.py: ".join(wrong))
    return message


def main():
    parser = argparse.ArgumentParser(description="The messages every port's launcher shows its players")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("list")
    add = commands.add_parser("add")
    add.add_argument("--title", required=True)
    add.add_argument("--text", default="")
    add.add_argument("--for", dest="ports")
    for name in ("id", "link", "button", "platforms", "below", "until", "es-title", "es-text", "es-button", "pt-title", "pt-text", "pt-button"):
        add.add_argument(f"--{name}")
    add.add_argument("--yes", action="store_true")
    remove = commands.add_parser("remove")
    remove.add_argument("id")
    remove.add_argument("--yes", action="store_true")
    args = parser.parse_args()

    message = build(args) if args.command == "add" else None
    data, sha = read()
    if args.command == "list":
        for one in data["messages"]:
            show(one)
        print(f"{len(data['messages'])} message(s)")
    elif args.command == "add":
        if any(one["id"] == message["id"] for one in data["messages"]):
            sys.exit(f"message.py: there is a message {message['id']} already")
        show(message)
        ports = ", ".join(message.get("for", [])) or "EVERY port"
        confirm(args, f"Show this to the players of {ports}?")
        data["messages"].append(message)
        write(data, sha, f"Message: {message['title']}")
        print(f"Published: {message['id']}")
    else:
        kept = [one for one in data["messages"] if one["id"] != args.id]
        if len(kept) == len(data["messages"]):
            sys.exit(f"message.py: there is no message {args.id}")
        show(next(one for one in data["messages"] if one["id"] == args.id))
        confirm(args, "Stop showing this?")
        data["messages"] = kept
        write(data, sha, f"Remove message {args.id}")
        print(f"Removed: {args.id}")


if __name__ == "__main__":
    main()
