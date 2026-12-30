"""Reports personal data in files that Git tracks or would add. python check_private.py [folder ...], default ModDrafts.

Exit code 1 with findings. It knows typical patterns and the values in local.json, so a clean result is no guarantee.
"""
import getpass, json, os, re, subprocess, sys
from pathlib import Path

drafts = Path(__file__).resolve().parents[1]
words = {os.environ.get('COMPUTERNAME', '')}
def collect(v):
    if isinstance(v, dict): [collect(x) for x in v.values()]
    elif isinstance(v, list): [collect(x) for x in v]
    elif isinstance(v, str): words.add(v)
for f in (drafts / 'local.json', drafts.parent / 'Documentation/local.json'):
    if not f.exists(): continue
    c = json.loads(f.read_text(encoding='utf-8-sig'))
    # the documentation file also holds relative and public values, only its absolute paths are private
    collect(c if f.parent == drafts else [c.get(k, '') for k in ('gamePath', 'vanillaPath', 'workspacePath', 'researchPath')])
for w in list(words):
    words.update(re.findall(r'^\\\\([^\\]+)\\', w))   # computer name of a network path
# every separator style: \ \\ / and the /c/ form of Git Bash
def pattern(w): return re.sub(r'(?:/|\\\\)+', lambda m: r'[\\/]+', re.escape(w).replace('\\ ', ' ')).replace(':', ':?')
own = [re.compile(pattern(w), re.I) for w in sorted(words) if len(w) > 3]
general = [
    ('user folder', re.compile(r'(?:\b[a-z]:|/[a-z])?[\\/]+users[\\/]+(?!public\b|default\b|<|%|\$|\.\.\.)[\w.-]+', re.I)),
    ('network path', re.compile(r'(?<![\\\w:.*)\]}"])\\\\(?:\\\\)?(?=[A-Za-z])[\w-]{3,}\\+[\w$-]{2,}')),
    ('mail address', re.compile(r'[\w.+-]+@(?!users\.noreply\.github\.com|noreply\.|example\.)[\w-]+\.[a-z]{2,}', re.I)),
    ('user name in a path', re.compile(r'(?<!github\.com)[\\/]' + re.escape(getpass.getuser()) + r'[\\/]', re.I)),
    ('key or token', re.compile(r'gh[pousr]_\w{20,}|BEGIN [A-Z ]*PRIVATE KEY')),
]
count = files = 0
for folder in [Path(p).resolve() for p in sys.argv[1:]] or [drafts]:
    listed = subprocess.run(['git', '-C', str(folder), 'ls-files', '-coz', '--exclude-standard'], capture_output=True, check=True).stdout
    for name in filter(None, listed.decode('utf-8').split('\0')):
        path = folder / name
        if not path.is_file(): continue
        files += 1
        # latin-1 keeps binary files such as pictures readable as well
        text = path.read_bytes().decode('latin-1')
        for n, line in enumerate(text.splitlines(), 1):
            hits = [(k, m[0]) for k, r in general for m in r.finditer(line)] + [('local.json', m[0]) for r in own for m in r.finditer(line)]
            for kind, hit in hits:
                count += 1; print(f'{name}:{n}: {kind}: {hit[:90]}')
print(f'{files} files, {count} findings')
sys.exit(count > 0)
