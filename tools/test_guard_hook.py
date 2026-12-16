"""Run by hand: py tools/test_guard_hook.py
Feeds commands to .claude/hooks/guard_testing_results.py and checks its exit code
(2 = blocked, 0 = passes). The hook only runs a read-only `git diff --cached`."""
import json
import os
import subprocess
import sys

HOOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '.claude', 'hooks',
                    'guard_testing_results.py')
NOTES = 'docs/testing ' + 'results.txt'  # the private file, spelled out only here
BLOCKED = [
    'git add -A', 'git add .', 'git add "."', "git add '.'", 'git add "docs/"',
    'git.exe add -A', 'Git add -A', 'GIT.EXE add --all',
    'C:\\Program Files\\Git\\cmd\\git.exe add -A',
    '"C:/Program Files/Git/cmd/git.exe" add -A', 'git -c a=b add -A',
    'git add "." && git commit -m x', 'git add -A; git commit -m x',
    'git add "' + NOTES + '"', 'git add ' + NOTES.replace('/', '\\'),
    'git.exe commit -m x ' + NOTES,
    'git stage -A', 'git stage "."',
]
PASSES = [
    'git add src/Foo.cpp', 'git add "src/Foo.cpp"', 'git status', 'git diff --cached --stat',
    'git add src/Foo.cpp && git commit -m x', 'ls', 'echo digit', 'Git status',
    'git commit -m "Explain git add . in docs"', "git commit -m 'Explain git add -A in docs'",
]


def run(cmd):
    p = subprocess.run([sys.executable, HOOK], input=json.dumps({'tool_input': {'command': cmd}}),
                       capture_output=True, text=True)
    return p.returncode


bad = 0
for cmd, want in [(c, 2) for c in BLOCKED] + [(c, 0) for c in PASSES]:
    got = run(cmd)
    if got != want:
        bad += 1
    print(('ok   ' if got == want else 'FAIL ') + str(got) + ' ' + cmd)
print('failures: %d' % bad)
sys.exit(1 if bad else 0)
