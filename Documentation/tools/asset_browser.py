"""Read local Anno 1800 research with file/line citations. Never update the checkout."""
import argparse
import hashlib
import re
import shutil
import subprocess
import sys

import asset_browser_catalog as catalog
from workspace_paths import DOC, REPOSITORY, configured_path

CLONE = REPOSITORY / 'Others/anno-asset-browser'
URL = 'https://github.com/Gosolceser1/anno-asset-browser'
RDA = CLONE / 'app/anno_rda_extract.py'
RESEARCH = DOC / 'out/asset-browser/release/anno_research.exe'


def revision():
    # Reading HEAD avoids invoking Git in the Windows sandbox. This is not a clean-tree check.
    git = CLONE / '.git'
    head = git / 'HEAD'
    if not head.is_file():
        return None
    ref = head.read_text().strip()
    if ref.startswith('ref: refs/heads/'):
        name = ref[5:]
        branch = git / name
        if branch.is_file():
            ref = branch.read_text().strip()
        elif (git / 'packed-refs').is_file():
            for row in (git / 'packed-refs').read_text('utf-8').splitlines():
                if row.endswith(' ' + name):
                    ref = row.split()[0]
                    break
    return ref if re.fullmatch('[a-f0-9]{40}', ref) else None


def sources(group):
    if group == 'native':
        for folder in ('reference', 'reverse-engineering', 'gameplay', 'foundations',
                       'lua', 'multiplayer', 'ui-and-resources'):
            for path in sorted((DOC / folder).rglob('*.md')):
                if path.name not in ('anno-asset-browser.md', 'AGENTS.md'):
                    yield path
    elif group == 'tools':
        for base in ('rust/research/src', 'rust/binja/src', 'rust/binja-host/src', 'rust/files/src'):
            yield from sorted((CLONE / base).rglob('*.rs'))
        for item in ('tools/dev/README.md', 'tools/dev/binja/README.md',
                     'app/anno_rda_extract.py', 'app/exe_interpreter.py',
                     'app/exe_instructions.py', 'app/asset_facts_1800.py'):
            path = CLONE / item
            if path.is_file():
                yield path
    else:
        for path in sorted((CLONE / 'docs/anno1800').rglob('*.md')):
            if ('names' in path.parts) == (group == 'names') and 'rendering' not in path.parts:
                yield path


def search(group, term, limit):
    # Keep one result per section, then prefer different files over repeated matches.
    needle = term.lower()
    hits = []
    for path in sources(group):
        heading = ''
        count = 0
        best = {}
        for number, line in enumerate(path.read_text('utf-8-sig').splitlines(), 1):
            if line.startswith('#') and path.suffix == '.md':
                heading = line.lstrip('# ').strip()[:90]
            pos = line.lower().find(needle)
            if pos < 0:
                continue
            count += 1
            score = 4 * (needle in path.stem.lower()) + 3 * (needle in heading.lower())
            score += 2 * line.startswith(('#', '//!', '///', '    anno_research '))
            if group == 'maps' and path.parent.name in ('runtime', 'gameplay'):
                score += 1
                # ParticipantID is often spelled "Participant identity" in the prose.
                if needle.endswith('id') and len(needle) > 4 and needle[:-2] in heading.lower():
                    score += 1
            if group == 'tools' and path.name == 'main.rs':
                score += 2
            if path.name == 'enum-profile-comparison.md':
                score += 1
            # A name table can have thousands of entries under a single heading.
            key = heading if heading and group != 'names' else number
            if len(best) >= limit and key not in best and score <= min(row[0] for row in best.values()):
                continue
            if key not in best or score > best[key][0]:
                start = max(0, pos - 65)
                excerpt = ('...' if start else '') + line[start:start + 190].strip()
                best[key] = (score, path, number, heading, excerpt)
                if len(best) > limit:
                    del best[min(best, key=lambda k: best[k][0])]
        if best:
            ranked = sorted(best.values(), key=lambda row: -row[0])
            for i, row in enumerate(ranked[:limit]):
                hits.append((i > 0, row[0], min(count, 100), *row[1:]))
    return sorted(hits, key=lambda row: (row[0], -row[1], -row[2]))[:limit]


def cargo():
    return configured_path('tools.cargo', required=False) or shutil.which('cargo')


def image(profile):
    path = (configured_path('nativeReferences.steamExe') if profile == 'steam'
            else configured_path('gamePath') / 'Bin/Win64/Anno1800.exe')
    # Reuse the host's authoritative build identities, never a storefront guess.
    profiles = (REPOSITORY / 'NativeModBase/profiles.h').read_text('utf-8')
    with path.open('rb') as stream:
        digest = hashlib.file_digest(stream, 'sha256').hexdigest()
    if not re.search(r'\{"' + profile + r'-\d+",\s*"' + digest + '"', profiles):
        raise SystemExit(f'Unknown {profile} image: {path} SHA-256 {digest}')
    return path, digest


def benchmark_errors(output, pairs):
    # The upstream CLI uses the first two columns and exits zero even for missed twins.
    expected = {}
    for line in pairs.lower().splitlines():
        if not line.strip():
            continue
        row = line.split()
        key = tuple(row[:2])
        if (len(row) not in (2, 3) or key in expected or
                (len(row) == 3 and row[2] not in ('1', '2', '3'))):
            return ['Invalid or duplicate fixture row: ' + line]
        expected[key] = int(row[2]) if len(row) == 3 else 1
    errors = [] if expected else ['Empty benchmark fixture']
    for src, dst, rank in re.findall(r'^(0x[0-9a-f]+) (0x[0-9a-f]+): (\d+) of \d+ ', output.lower(), re.M):
        ceiling = expected.pop((src, dst), 0)
        if not 1 <= int(rank) <= ceiling:
            errors.append(f'{src} -> {dst}: rank {rank}, expected 1..{ceiling}')
    errors.extend(f'{src} -> {dst}: missing rank' for src, dst in expected)
    return errors


def benchmark_passed(output, pairs):
    return not benchmark_errors(output, pairs)


def research(args, rev):
    stamp = RESEARCH.with_suffix('.revision')
    if args.build:
        if not cargo() or not rev:
            raise SystemExit('Check --status, tools.cargo and the local checkout.')
        command = [str(cargo()), 'build', '--locked', '--offline', '--release',
                   '-p', 'anno_research', '--bin', 'anno_research',
                   '--target-dir', str(RESEARCH.parents[1])]
        result = subprocess.run(command, cwd=CLONE / 'rust', check=False)
        if result.returncode == 0 and RESEARCH.is_file() and rev == revision():
            stamp.write_text(rev + '\n', encoding='ascii')
            return 0
        return result.returncode or 1
    if not RESEARCH.is_file() or not rev or not stamp.is_file() or stamp.read_text().strip() != rev:
        raise SystemExit('Missing or outdated anno_research. Review the clone and run --build.')
    action = args.research
    values = args.values
    if action == 'benchmark':
        action = 'twin'
        fixture = DOC / 'tests/asset_browser_pairs.tsv'
        values = ['@' + str(fixture)]
    elif any(value.startswith(('-', '@')) for value in values):
        raise SystemExit('Pass literal tags or hex values, not options or files.')
    source, digest = image(args.profile)
    data = catalog.load() if args.profile == 'ubisoft' and args.research != 'benchmark' else {}
    if data and data['binaryHash'] != digest:
        print('Catalogue image mismatch. Skipping labels.', file=sys.stderr)
        data = {}
    if action == 'about':
        # Upstream about insists on Steam discovery even with an explicit --exe.
        print('[Local overview | documentation, catalogue and EXE only]')
        term = values[0]
        show_documents(args, rev, term, args.limit or 2)
        named = catalog.named_va(data, term)
        if named or catalog.VA.fullmatch(term):
            action, values = 'refs', [named or term]
        else:
            action = 'tag'
        print(f'[{args.profile} {action}]', flush=True)
    if action in ('refs', 'callers', 'short', 'twin', 'schema') and args.research != 'benchmark':
        values = [catalog.named_va(data, v) or v for v in values]
        if not all(catalog.VA.fullmatch(v) for v in values):
            raise SystemExit('Use full 0x... VAs or unique function names from the matching Ubisoft catalogue.')
    command = [str(RESEARCH), '1800', action, *values, '--exe', str(source)]
    if action == 'twin':
        target, _ = image('steam' if args.profile == 'ubisoft' else 'ubisoft')
        command += ['--other', str(target)]
    if args.span:
        command += ['--in', *args.span]
    if args.limit is not None:
        command += ['--limit', str(args.limit)]
    if args.raw and args.research != 'benchmark':
        return subprocess.run(command, cwd=CLONE, check=False).returncode
    result = subprocess.run(command, cwd=CLONE, stdout=subprocess.PIPE, encoding='utf-8', check=False)
    output = result.stdout
    if args.research == 'benchmark':
        errors = benchmark_errors(output, fixture.read_text('utf-8'))
        if args.raw or result.returncode:
            print(output, end='')
        else:
            print('\n'.join(line for line in output.splitlines()
                            if not re.match(r'^0x\w+ 0x\w+: 1 of ', line)))
        for error in errors:
            print(error, file=sys.stderr)
        return result.returncode or int(bool(errors))
    if result.returncode:
        print(output, end='')
        return result.returncode
    if action == 'short' and len(output.splitlines()) > (args.limit or 60):
        print('\n'.join(output.splitlines()[:args.limit or 60]))
        print('... use --raw for the complete formula listing')
    else:
        print(output, end='')
    # Twin candidates refer to the other image. Only the input belongs to this catalogue.
    if action in ('refs', 'callers', 'short', 'twin', 'schema'):
        pairs = catalog.reference_pairs(DOC / 'tests/asset_browser_pairs.tsv', args.profile, values)
        if pairs:
            print('[Audited pairs | Documentation/tests/asset_browser_pairs.md]')
            print('\n'.join(pairs))
    if data:
        rows = catalog.mentioned(data, values, '' if action == 'twin' else output)
        catalog.show(data, rows, args.limit or 4)
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('term', nargs='?', help='literal text, e.g. ParticipantID')
    parser.add_argument('--scope', choices=('both', 'maps', 'native', 'names', 'tools', 'contracts'), default='both')
    parser.add_argument('--limit', type=int, help='results per source group (4) or upstream limit')
    parser.add_argument('--links', action='store_true', help='include upstream HEAD permalinks')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--status', action='store_true')
    mode.add_argument('--changes', action='store_true', help='show the last relevant update report')
    mode.add_argument('--order', action='store_true', help='read local RDA load order')
    mode.add_argument('--stat', metavar='VIRTUAL_PATH', help='show RDA layers without extraction')
    mode.add_argument('--build', action='store_true', help='build the local research CLI offline')
    mode.add_argument('--research', choices=('twin', 'callers', 'tag', 'schema', 'writers',
                                            'readers', 'storers', 'benchmark', 'refs',
                                            'slots', 'short', 'about'))
    parser.add_argument('--raw', action='store_true', help='preserve upstream research output')
    parser.add_argument('--profile', choices=('ubisoft', 'steam'), default='ubisoft')
    parser.add_argument('--span', nargs=2, metavar=('FIRST', 'LAST'), help='VA range for writers')
    parser.add_argument('extra', nargs='*')
    args = parser.parse_args()
    args.values = ([args.term] if args.term else []) + args.extra
    if args.limit is not None and args.limit < 1:
        parser.error('Expected a positive limit.')
    if args.span and (args.research != 'writers' or
                      not all(re.fullmatch(r'0x[0-9a-fA-F]+', x) for x in args.span) or
                      int(args.span[0], 16) >= int(args.span[1], 16)):
        parser.error('--span requires writers and two increasing hex VAs (0x...).')
    if args.research == 'benchmark' and (args.profile != 'ubisoft' or args.values):
        parser.error('The benchmark uses fixed Ubisoft to Steam pairs.')
    if args.research and args.research != 'benchmark' and not args.values:
        parser.error('Research requires a value.')
    if args.scope == 'contracts' and args.profile != 'ubisoft':
        parser.error('The curated catalogue covers Ubisoft only.')
    if args.research == 'slots' and (not 1 <= len(args.values) <= 2 or
                                    not catalog.VA.fullmatch(args.values[0]) or
                                    (args.extra and not re.fullmatch(r'[1-9][0-9]*', args.extra[0]))):
        parser.error('slots expects a full VA and optionally a positive decimal count.')
    if args.research == 'about' and (len(args.values) != 1 or args.raw):
        parser.error('Local about accepts one term without --raw.')
    if args.research or args.build:
        return research(args, revision())
    if args.extra:
        parser.error('Quote multi-word search terms.')
    args.limit = args.limit or 4
    rev = revision()
    report = RESEARCH.parents[1] / 'changes.md'
    if args.changes:
        if not report.is_file():
            raise SystemExit('No local update report yet. See asset_browser_report.ps1.')
        print(report.read_text('utf-8-sig'))
        return 0
    if args.status:
        print('Last relevant report:', report if report.is_file() else 'none')
        print('Upstream HEAD:', rev or 'unknown', CLONE)
        game = configured_path('gamePath', required=False)
        print('RDA script:', RDA.is_file(), 'file.db:', bool(game and (game / 'maindata/file.db').is_file()))
        print('Python:', sys.executable, 'Cargo:', cargo() or 'not configured')
        stamp = RESEARCH.with_suffix('.revision')
        print('Built HEAD:', stamp.read_text().strip() if stamp.is_file() else 'unknown')
        print('Present:' if RESEARCH.is_file() else 'Absent:', RESEARCH)
        return 0
    if args.order or args.stat is not None:
        if not RDA.is_file():
            parser.error(f'Missing {RDA}. See {URL}')
        if args.stat is not None and (not args.stat.strip() or args.stat.startswith('-')):
            parser.error('Expected an archive path such as data/config/export/main/asset/assets.xml')
        # Only expose read-only subcommands. The upstream default without a command extracts files.
        action = ['order'] if args.order else ['stat', args.stat]
        return subprocess.run([sys.executable, '-B', '-X', 'utf8', str(RDA), *action,
                               '--game', '1800', '--game-dir', str(configured_path('gamePath')),
                               '--json'], check=False).returncode
    if not args.term or not args.term.strip() or args.limit < 1:
        parser.error('Supply a search term and a positive limit, or use --help')
    found = show_documents(args, rev, args.term, args.limit)
    if args.profile == 'ubisoft' and args.scope in ('contracts', 'both', 'native'):
        data = catalog.load()
        found = catalog.show(data, catalog.lookup(data, args.term), args.limit) or found
    return 0 if found else 1


def show_documents(args, rev, term, limit):
    if args.scope == 'contracts':
        return False
    groups = ['maps', 'native'] if args.scope == 'both' else [args.scope]
    if args.scope != 'native':
        print('External leads | HEAD', rev or 'unknown', '| paths relative to Native')
        if not (CLONE / 'docs/anno1800').is_dir():
            print('Missing Anno 1800 reference checkout. See', URL, file=sys.stderr)
    found = False
    for group in groups:
        rows = search(group, term, limit)
        print(f'[{group}]' if rows else f'[{group}] no matches')
        for _, _, _, path, number, heading, excerpt in rows:
            found = True
            print(f'{path.relative_to(REPOSITORY).as_posix()}:{number}  {heading}')
            print('  ' + excerpt)
            if args.links and rev and group != 'native':
                print(f'  {URL}/blob/{rev}/{path.relative_to(CLONE).as_posix()}#L{number}')
    return found


if __name__ == '__main__':
    sys.exit(main())
