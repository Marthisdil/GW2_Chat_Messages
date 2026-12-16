"""PreToolUse hook: never stage or commit the owner's private test notes.

`docs/testing results.txt` stays untracked on purpose. This blocks (exit 2) a Bash or PowerShell
command that would add it to git: one that names it in a git add/commit/stage command, a
`git add` of everything (-A, --all, ".", "docs", "*", ":/"), or a `git commit` while it's
already staged. Anything else passes (exit 0). A hook error also passes, so a broken hook never
blocks normal work.
"""
import json
import os
import re
import subprocess
import sys

PRIVATE = 'docs/testing results.txt'

# git as typed: any case, an optional folder in front, an optional .exe (SEC-059).
GIT = r'(?<![\w.-])(?:[^\s;&|]*/)?git(?:\.exe)?["\']?'
# A `git ... add` and whatever follows it up to the next ; & | or newline.
ADD_RE = re.compile(GIT + r'(?:\s+-[cC]\s+\S+|\s+--?\S+)*\s+(?:add|stage)\b([^;&|\n]*)', re.I)
BROAD = re.compile(r'(?:^|\s)(?:-A|--all|-[a-zA-Z]*A[a-zA-Z]*|\.|\./|docs|docs/|\./docs/?|\*|:/|:)(?=\s|$)')
COMMIT_RE = re.compile(GIT + r'(?:\s+-[cC]\s+\S+|\s+--?\S+)*\s+commit\b', re.I)
NAMED_RE = re.compile(GIT + r'[^;&|\n]*\b(add|commit|stage|mv)\b', re.I)


def block(reason):
    sys.stderr.write('Blocked: ' + reason + ' ("' + PRIVATE + '" must stay untracked: '
                     'stage files by name instead.)\n')
    sys.exit(2)


def main():
    try:
        data = json.load(sys.stdin)
    except Exception:
        return 0
    cmd = (data.get('tool_input') or {}).get('command') or ''
    if 'git' not in cmd.lower():
        return 0
    norm = cmd.replace('\\', '/')
    unquoted = norm.replace('"', '').replace("'", '')  # for the file name only
    # A commit message is text, not a command: empty it before looking for an add in the command.
    norm = re.sub(r'(-m|--message)(\s+|=)("[^"]*"|\'[^\']*\')', r'\1 ""', norm)

    if 'testing results' in unquoted and NAMED_RE.search(norm):
        block('this git command names the private notes file.')

    for m in ADD_RE.finditer(norm):
        # Refused even when a commit follows in the same command: nothing is staged yet when
        # this hook runs, so the broad add itself is what has to be stopped.
        # Quotes only in this add's arguments: git add "." is git add . (a commit message that
        # mentions an add is not an add).
        if BROAD.search(m.group(1).replace('"', '').replace("'", '')):
            block('"git add' + m.group(1).rstrip() + '" would stage everything, the private notes too.')

    if COMMIT_RE.search(norm):
        root = os.environ.get('CLAUDE_PROJECT_DIR') or os.getcwd()
        try:
            staged = subprocess.run(['git', '-C', root, 'diff', '--cached', '--name-only'],
                                    capture_output=True, text=True, timeout=10).stdout
        except Exception:
            staged = ''
        if PRIVATE in staged.splitlines():
            block('the private notes are staged; run git restore --staged on them first.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
