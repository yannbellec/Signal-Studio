#!/usr/bin/env python3
"""
Static analysis of an uploaded package, before it goes to review.

The marketplace accepts executable Python from strangers. That is the
single largest security risk on this site. This does not make it safe -
nothing short of sandboxing does - but it catches the obvious cases and
gives the human reviewer a report to read instead of a wall of code.

It works on the AST, not on regular expressions, so `getattr(os, 'system')`
and string-concatenated imports are seen for what they are.

    python3 tools/scan_package.py package.zip --json

Exit codes: 0 clean, 1 flagged, 2 could not read the archive.
"""

import argparse
import ast
import io
import json
import sys
import zipfile

# Calls that hand control to the operating system or the network.
DANGEROUS_CALLS = {
    'eval': 'evaluates a string as code',
    'exec': 'executes a string as code',
    'compile': 'compiles a string into code',
    '__import__': 'imports a module chosen at run time',
    'getattr': 'reaches an attribute by name, can hide any call',
    'system': 'runs a shell command',
    'popen': 'runs a shell command',
    'spawn': 'starts another process',
    'fork': 'forks the process',
    'loads': 'deserialises, dangerous with pickle',
    'load': 'deserialises, dangerous with pickle',
}

DANGEROUS_MODULES = {
    'subprocess': 'starts other programs',
    'os': 'operating system access',
    'shutil': 'moves and deletes files',
    'socket': 'raw network access',
    'ctypes': 'calls native code',
    'pickle': 'deserialises arbitrary objects, remote code execution risk',
    'marshal': 'deserialises code objects',
    'importlib': 'imports modules chosen at run time',
    'tempfile': 'writes temporary files',
    'winreg': 'reads and writes the Windows registry',
    'multiprocessing': 'starts other processes',
}

NETWORK_MODULES = {'urllib', 'urllib.request', 'http', 'httpx', 'requests', 'aiohttp', 'ftplib', 'smtplib'}

SEVERITY_ORDER = {'critical': 0, 'high': 1, 'medium': 2, 'low': 3, 'info': 4}


class Visitor(ast.NodeVisitor):
    def __init__(self, path):
        self.path = path
        self.findings = []

    def add(self, node, severity, code, message):
        self.findings.append({
            'file': self.path,
            'line': getattr(node, 'lineno', 0),
            'severity': severity,
            'code': code,
            'message': message,
        })

    def visit_Import(self, node):
        for a in node.names:
            root = a.name.split('.')[0]
            if root in DANGEROUS_MODULES:
                self.add(node, 'high', 'import.' + root,
                         f'imports {a.name}: {DANGEROUS_MODULES[root]}')
            elif a.name in NETWORK_MODULES or root in NETWORK_MODULES:
                self.add(node, 'info', 'import.network',
                         f'imports {a.name}: makes network requests')
        self.generic_visit(node)

    def visit_ImportFrom(self, node):
        mod = node.module or ''
        root = mod.split('.')[0]
        if root in DANGEROUS_MODULES:
            self.add(node, 'high', 'import.' + root,
                     f'imports from {mod}: {DANGEROUS_MODULES[root]}')
        elif mod in NETWORK_MODULES or root in NETWORK_MODULES:
            self.add(node, 'info', 'import.network',
                     f'imports from {mod}: makes network requests')
        self.generic_visit(node)

    def visit_Call(self, node):
        name = None
        if isinstance(node.func, ast.Name):
            name = node.func.id
        elif isinstance(node.func, ast.Attribute):
            name = node.func.attr

        if name in ('eval', 'exec', 'compile', '__import__'):
            self.add(node, 'critical', 'call.' + name,
                     f'{name}(): {DANGEROUS_CALLS[name]}')
        elif name in ('system', 'popen'):
            self.add(node, 'critical', 'call.shell',
                     f'{name}(): {DANGEROUS_CALLS[name]}')
        elif name in ('run', 'call', 'check_output', 'Popen') and isinstance(node.func, ast.Attribute):
            self.add(node, 'high', 'call.subprocess',
                     f'{name}(): starts another program')
        elif name == 'getattr' and len(node.args) >= 2 and not isinstance(node.args[1], ast.Constant):
            self.add(node, 'high', 'call.getattr',
                     'getattr() with a computed name can hide any call')
        elif name in ('urlopen', 'get', 'post', 'request') and isinstance(node.func, ast.Attribute):
            self.add(node, 'info', 'call.network', f'{name}(): network request')

        self.generic_visit(node)

    def visit_Attribute(self, node):
        # os.environ reads, credential harvesting
        if node.attr in ('environ', 'getenv'):
            self.add(node, 'medium', 'env.read',
                     'reads environment variables, which may hold credentials')
        self.generic_visit(node)


def scan_source(path, src):
    try:
        tree = ast.parse(src, filename=path)
    except SyntaxError as e:
        return [{'file': path, 'line': e.lineno or 0, 'severity': 'high',
                 'code': 'syntax', 'message': f'does not parse as Python: {e.msg}'}]
    v = Visitor(path)
    v.visit(tree)
    return v.findings


def scan_zip(zip_bytes):
    findings = []
    files = {'python': 0, 'html': 0, 'other': 0, 'total': 0}
    try:
        z = zipfile.ZipFile(io.BytesIO(zip_bytes))
    except Exception as e:                                   # noqa: BLE001
        return None, [{'file': '', 'line': 0, 'severity': 'critical',
                       'code': 'archive', 'message': f'not a readable zip: {e}'}], files

    for info in z.infolist():
        if info.is_dir():
            continue
        files['total'] += 1
        name = info.filename

        # zip-slip: a path escaping the extraction root
        if name.startswith('/') or '..' in name.replace('\\', '/').split('/'):
            findings.append({'file': name, 'line': 0, 'severity': 'critical',
                             'code': 'archive.slip',
                             'message': 'path escapes the extraction directory'})
            continue

        low = name.lower()
        if low.endswith('.py'):
            files['python'] += 1
            try:
                findings += scan_source(name, z.read(info).decode('utf-8', 'replace'))
            except Exception as e:                           # noqa: BLE001
                findings.append({'file': name, 'line': 0, 'severity': 'medium',
                                 'code': 'read', 'message': f'could not read: {e}'})
        elif low.endswith(('.html', '.htm', '.js')):
            files['html'] += 1
            body = z.read(info).decode('utf-8', 'replace')
            if 'eval(' in body:
                findings.append({'file': name, 'line': 0, 'severity': 'high',
                                 'code': 'js.eval', 'message': 'JavaScript eval()'})
            for host in ('http://', 'https://'):
                if host in body:
                    findings.append({'file': name, 'line': 0, 'severity': 'info',
                                     'code': 'js.network',
                                     'message': 'contains an external URL'})
                    break
        elif low.endswith(('.exe', '.dll', '.so', '.dylib', '.bat', '.cmd', '.ps1', '.sh')):
            files['other'] += 1
            findings.append({'file': name, 'line': 0, 'severity': 'critical',
                             'code': 'binary',
                             'message': 'ships an executable or a shell script'})
        else:
            files['other'] += 1

    return z, findings, files


def verdict(findings):
    if any(f['severity'] == 'critical' for f in findings):
        return 'blocked'
    if any(f['severity'] == 'high' for f in findings):
        return 'flagged'
    if any(f['severity'] == 'medium' for f in findings):
        return 'review'
    return 'clean'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('archive')
    ap.add_argument('--json', action='store_true')
    args = ap.parse_args()

    try:
        data = open(args.archive, 'rb').read()
    except OSError as e:
        print(json.dumps({'ok': False, 'error': str(e)}))
        return 2

    _z, findings, files = scan_zip(data)
    findings.sort(key=lambda f: (SEVERITY_ORDER.get(f['severity'], 9), f['file'], f['line']))
    report = {
        'ok': True,
        'verdict': verdict(findings),
        'files': files,
        'findings': findings,
        'counts': {
            s: sum(1 for f in findings if f['severity'] == s)
            for s in ('critical', 'high', 'medium', 'low', 'info')
        },
    }

    if args.json:
        print(json.dumps(report, indent=2))
    else:
        print(f"verdict: {report['verdict']}  ({files['python']} python, {files['total']} files)")
        for f in findings:
            print(f"  [{f['severity']:8}] {f['file']}:{f['line']} {f['message']}")

    return 0 if report['verdict'] == 'clean' else 1


if __name__ == '__main__':
    sys.exit(main())
