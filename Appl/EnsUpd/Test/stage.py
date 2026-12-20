"""Build the disposable Linux x86-64 Ensemble Update test installation."""
from pathlib import Path
import argparse
import hashlib
import os
import re
import shutil
import subprocess
import tempfile
import zipfile

HOME = Path.home()
REPO = Path(__file__).resolve().parents[3]
PACK = REPO.parent / 'pcgeos-packaging'
APP = Path('Appl/EnsUpd')
ROOT = HOME / 'EnsUpdTest'
SERVER = ROOT / 'Server'
ZIPS = SERVER / 'public/zips'
ORIGIN = 'https://localhost:8443'
KEYS = HOME / '.local/share/EnsUpdTest'
# Pin the original NC and Basebox releases before unpacking any files.
ASSETS = {
    'EN': ('pcgeos-ensemble_nc', '3055f64a0f320a306c76f0577aaef7a5d965939b4f1b5f101e07a585c1ec4b88'),
    'DE': ('pcgeos-ensemble_german', 'cfe28c0122fd74955fbe2c32b54af6d4a9297020c016451557543e75dd497d99'),
    'BB': ('pcgeos-basebox', '617e401fe263cf99ee31e0752dbbad6c8610acaf1783527f8980d3cb853dab73'),
}


def asset(work, kind):
    stem, digest = ASSETS[kind]
    for path in (HOME / 'Downloads').glob(stem + '*.zip'):
        if hashlib.sha256(path.read_bytes()).hexdigest() == digest:
            return path
    release = 'pcgeos-basebox/releases/download/2.2-beta1' if kind == 'BB' else 'pcgeos/releases/download/6.0-beta1'
    path = work / (stem + '.zip')
    subprocess.run(['curl', '-fsSL', '--proto', '=https', '--proto-redir', '=https',
                    '-o', path, f'https://github.com/bluewaysw/{release}/{path.name}'], check=True)
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f'Unexpected release archive: {path.name}')
    return path


def build(work):
    # Keep the regular EC and NC geodes and their dependencies intact.
    obj = work / 'Installed' / APP
    obj.mkdir(parents=True)
    (work / APP).mkdir(parents=True)
    (work / APP / 'Art').symlink_to(REPO / APP / 'Art')
    for name in ['Include', 'CInclude', 'Library', 'Tools', 'bin', 'Installed/Include']:
        (work / name).symlink_to(REPO / name)
    for name in ['ensupd.gp', 'contract.h', 'package.h']:
        shutil.copyfile(REPO / APP / name, work / APP / name)
    src = (REPO / APP / 'ensupd.goc').read_bytes()
    (work / APP / 'ensupd.goc').write_bytes(
        b'#define ENSUPD_ORIGIN "' + ORIGIN.encode() + b'"\n' + src)
    for name in ['Makefile', 'dependencies.mk']:
        shutil.copyfile(REPO / 'Installed' / APP / name, obj / name)
    subprocess.run([HOME / 'pcgeos-tools/aihelp.py', 'build', APP], cwd=work,
                   env=dict(os.environ, ROOT_DIR=str(work), PCGEOS_SRC=str(work)), check=True)
    exe = obj / 'ensupd.geo'
    if ORIGIN.encode() not in exe.read_bytes() or b'service.bluewaysw.de' in exe.read_bytes():
        raise ValueError('Incorrect staging origin')
    return exe


def certificates(work):
    # Keep both private keys outside the directory that DOS can access.
    def openssl(*args):
        subprocess.run(['openssl', *args], cwd=work, check=True, stdout=subprocess.DEVNULL)

    root = SERVER / 'ca.pem'
    leaf = SERVER / 'localhost.pem'
    key = KEYS / 'localhost.key'
    openssl('genrsa', '-out', 'issuer.key', '2048')
    openssl('req', '-new', '-x509', '-key', 'issuer.key', '-sha256', '-days', '365',
            '-subj', '/CN=EnsUpd local test CA', '-out', root,
            '-addext', 'basicConstraints=critical,CA:TRUE,pathlen:0',
            '-addext', 'subjectKeyIdentifier=hash',
            '-addext', 'keyUsage=critical,keyCertSign,cRLSign')
    openssl('genrsa', '-out', key, '2048')
    openssl('req', '-new', '-key', key, '-subj', '/CN=localhost', '-out', 'server.csr')
    (work / 'extensions').write_text('basicConstraints=critical,CA:FALSE\n'
        'subjectAltName=DNS:localhost\nextendedKeyUsage=serverAuth\n'
        'subjectKeyIdentifier=hash\nauthorityKeyIdentifier=keyid:always\n'
        'keyUsage=digitalSignature,keyEncipherment\n')
    openssl('x509', '-req', '-in', 'server.csr', '-CA', root, '-CAkey', 'issuer.key',
            '-set_serial', '2', '-sha256', '-days', '365', '-extfile', 'extensions', '-out', leaf)
    (work / 'issuer.key').unlink()
    openssl('verify', '-x509_strict', '-CAfile', root, '-verify_hostname', 'localhost', leaf)
    return root.read_bytes()


def local_trust(data, ca):
    # Basebox 2.2-beta1 reads ROOT_CA_DEF from its read-only data section.
    # Only the disposable Linux copies trust the staging issuer. Keep the
    # size of the PEM data unchanged. No TLS code or host settings change.
    start = data.index(b'GlobalSign Root CA\r\n==================\r\n-----BEGIN CERTIFICATE-----')
    end = data.index(b'\0', start)
    if end - start != 0x3af28 or data[start:end].count(b'BEGIN CERTIFICATE') != 154:
        raise ValueError('Unexpected Basebox certificate bundle')
    # Remove the descriptive text to make room for the test issuer.
    roots = re.findall(b'-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----',
                       data[start:end], re.S)
    bundle = ca + b'\n'.join(roots) + b'\n'
    if len(roots) != 154 or len(bundle) > end - start:
        raise ValueError('Cannot retain the public roots')
    return data[:start] + bundle.ljust(end - start, b'\n') + data[end:]


def fixture(source, kind, tag, ca):
    box = kind == 'BB'
    name = tag + ('.zip' if box else f'-{kind}-pm32.zip')
    component = 'BASEBOX' if box else 'FREEGEOS'
    prefix = f'ENSEMBLE/{component}/{tag}/'
    with zipfile.ZipFile(ZIPS / name, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=1) as out:
        for entry in source.infolist():
            path = entry.filename.replace('202BETA1' if box else '600BETA1', tag)
            data = source.read(entry)
            if path == 'ENSEMBLE/SETUP.BAT':
                data = data.replace(b'600beta1', tag.encode())
            elif path == prefix + 'BOOT/NET.INI':
                meta = f'[system]\r\nversionTag = {tag}\r\nlanguageTag = {kind}\r\nplatform = pm32\r\n'
                data = data.replace(b'[system]\r\n', meta.encode(), 1)
                data = data.replace(b'execOnStartup = {\r\n', b'execOnStartup = {\r\nEnsemble Update\r\n', 1)
                data += b'\r\n[hostfs]\r\ndrives = {\r\nENSROOT=.\r\n}\r\ndrives.list = merged\r\n'
            elif path == prefix + 'binl64/basebox':
                data = local_trust(data, ca)
            target = zipfile.ZipInfo(path, entry.date_time)
            target.external_attr = entry.external_attr
            target.create_system = entry.create_system
            out.writestr(target, data, compress_type=zipfile.ZIP_STORED if entry.is_dir() else zipfile.ZIP_DEFLATED,
                         compresslevel=1)
        if box:
            for ext in ['sh', 'cmd']:
                script = 'ensemble-run.' + ext
                data = (PACK / 'templ' / script).read_bytes().replace(b'{{BASEBOX_BUILD}}', tag.encode())
                target = zipfile.ZipInfo('ENSEMBLE/BASEBOX/' + script)
                target.external_attr = (0o100755 if ext == 'sh' else 0o100644) << 16
                out.writestr(target, data.replace(b'{{WINDOWS_BASEBOX_EXE}}', b'basebox.exe'))
        release = '2.2-beta1' if box else '6.0-beta1'
        out.writestr(prefix + 'PATCHED.TXT', f'Component={component}\r\nSource={release}\r\nFixture={tag}\r\n')
    with zipfile.ZipFile(ZIPS / name) as check:
        if check.testzip() is not None:
            raise ValueError(name)
    print(name, flush=True)


def rebuild():
    dest = ROOT / 'ENSEMBLE/WORLD/ENSUPD.GEO'
    if not dest.is_file() or dest.is_symlink() or ORIGIN.encode() not in dest.read_bytes():
        raise SystemExit(f'Expected an existing staging geode at {dest}.')
    with tempfile.TemporaryDirectory(prefix='EnsUpd', dir=HOME / 'pcgeos-tools/temp') as tmp:
        exe = build(Path(tmp) / 'Build')
        # Replace the geode only after the staging build and copy succeed.
        with tempfile.TemporaryDirectory(prefix='EnsUpd', dir=dest.parent) as folder:
            copy = Path(folder) / dest.name
            shutil.copyfile(exe, copy)
            shutil.copymode(dest, copy)
            for fd in Path('/proc').glob('[0-9]*/fd/*'):
                try:
                    if fd.samefile(dest):
                        raise SystemExit('Close Ensemble Update and run --rebuild again.')
                except (FileNotFoundError, PermissionError):
                    continue
            copy.replace(dest)
    print('Updated:', dest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rebuild', action='store_true',
                        help='Replace only the updater in an existing test installation.')
    args = parser.parse_args()
    os.umask(0o077)
    (HOME / 'pcgeos-tools/temp').mkdir(exist_ok=True)
    if args.rebuild:
        return rebuild()
    if ROOT.exists() or KEYS.exists():
        raise SystemExit('Move the existing EnsUpdTest installation and keys before creating a new one.')
    with tempfile.TemporaryDirectory(prefix='EnsUpd', dir=HOME / 'pcgeos-tools/temp') as tmp:
        work = Path(tmp)
        exe = build(work / 'Build')
        sources = {kind: asset(work, kind) for kind in ASSETS}
        ZIPS.mkdir(parents=True)
        KEYS.mkdir(parents=True)
        ca = certificates(work)
        for kind, path in sources.items():
            with zipfile.ZipFile(path) as source:
                tags = ['202', 'BLD573'] if kind == 'BB' else ['600', '600BETA1', 'BLD1765']
                for tag in tags:
                    fixture(source, kind, tag, ca)
        shutil.copyfile(REPO / APP / 'Test/serve.py', SERVER / 'serve.py')
        env = dict(os.environ, GEOS_ZIP_URL=(ZIPS / '600-EN-pm32.zip').as_uri(),
                   BASEBOX_ZIP_URL=(ZIPS / '202.zip').as_uri(),
                   OUTPUT_DIR=str(work / 'Package'), DELETE_STAGED_ENSEMBLE_DIRS='no',
                   BUILD_OPTIONAL_VARIANTS='no', TEMPLATE_DIR=str(PACK / 'templ'))
        subprocess.run([PACK / 'pack-ensemble.sh'], cwd=work, env=env, check=True, stdout=subprocess.DEVNULL)
        tree = work / 'Package/english/ENSEMBLE'
        (tree / 'WORLD').mkdir(exist_ok=True)
        shutil.copyfile(exe, tree / 'WORLD/ENSUPD.GEO')
        shutil.move(tree, ROOT / 'ENSEMBLE')
        shutil.copy(REPO / APP / 'Test/start.sh', ROOT / 'start.sh')
        print('Ready:', ROOT / 'start.sh')


if __name__ == '__main__':
    main()
