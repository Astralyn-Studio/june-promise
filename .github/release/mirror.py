"""Append missing public previews. Never push Git refs, edit or remove a release."""
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import json
import os
import re
import secrets
import subprocess
import sys
import time
import urllib.error
import urllib.request
import zipfile

GH = "Astralyn-Studio/june-promise"
GT = "Astralyn/june-promise"
API = "https://gitee.com/api/v5/repos/" + GT
ZIP, SUM = "JunePromise-P5-x64.zip", "SHA256SUMS.txt"
HISTORY = {
    "v0.6.0-preview": "0186b8328b731ebdf2e123f3c31cdcd4abb6921e9234f817565184a405e4fd40",
    "v0.6.1-preview": "a8215aba9f372465a7408b933bffae30193fc13099a23fa6d3c61b46367df786",
    "v0.6.2-preview": "d58cc11b54b94cda0987b9ed5c36ca7cb3000b62b91c4b60489c9d40c43bdb64",
}
ALLOWED = set("""Diagnostics.cmd Font-License.txt Fullscreen-GDI.cmd Fullscreen.cmd
Graphics-Check.cmd JunePromise.exe Liberation-OFL.txt Noto-OFL.txt Offline.cmd
SHA256SUMS Summer.cmd Verify-Pudong.ps1 WINDOWS.md Wallpaper.cmd Windbell-Dusk.cmd
Windows-Check.ps1 Winter.cmd ZSTD-LICENSE.txt 使用说明.txt""".split())


def check(ok, message):
    if not ok:
        raise RuntimeError(message)


def log(message):
    print(message, flush=True)
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as f:
            print(message + "\n", file=f)


def get(url, missing=False, binary=False):
    # No credentials are sent on reads or download redirects.
    try:
        with urllib.request.urlopen(url, timeout=100) as response:
            value = response.read(64 << 20)
    except urllib.error.HTTPError as e:
        if missing and e.code == 404:
            return None
        raise
    return value if binary else json.loads(value)


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        return None


def post(path, fields, asset=None):
    # Multipart only to the fixed API host. No token in URL, CLI, files or exception text.
    boundary = secrets.token_hex(30)
    parts = []
    for name, val in dict(fields, access_token=os.environ["GITEE_TOKEN"]).items():
        parts.append(f'--{boundary}\r\nContent-Disposition: form-data; name="{name}"\r\n\r\n{val}\r\n'.encode())
    if asset:
        name, data = asset
        parts.append(f'--{boundary}\r\nContent-Disposition: form-data; name="file"; filename="{name}"\r\nContent-Type: application/octet-stream\r\n\r\n'.encode() + data + b'\r\n')
    parts.append(f'--{boundary}--\r\n'.encode())
    req = urllib.request.Request(API + path, data=b''.join(parts),
        headers={'Content-Type': 'multipart/form-data; boundary=' + boundary})
    with urllib.request.build_opener(NoRedirect).open(req, timeout=180) as r:
        check(r.status == 201, "unexpected create status")


def validate(tag, meta, data):
    check(meta['tag_name'] == tag and meta['prerelease'] is True and not meta['draft'], 'not a published preview')
    digest = sha256(data[ZIP]).hexdigest()
    check(HISTORY.get(tag, digest) == digest, 'historic release changed')
    check(data[SUM].decode().strip() == digest + '  ' + ZIP, 'SHA256SUMS.txt mismatch')
    with zipfile.ZipFile(BytesIO(data[ZIP])) as z:
        names = [x.filename if x.flag_bits & 2048 else x.filename.encode('cp437').decode() for x in z.infolist()]
        check(len(names) == len(set(names)) and {'JunePromise.exe','SHA256SUMS'} <= set(names) <= ALLOWED,
              'unexpected, duplicate or private ZIP entry')
        check(sum(x.file_size for x in z.infolist()) < 100 << 20 and z.testzip() is None, 'invalid archive')
    return digest


def refs(host, repo):
    out = subprocess.check_output(['git','ls-remote','--tags','https://'+host+'/'+repo+'.git'],
                                   text=True,timeout=60)
    result = {}
    for line in sorted(out.splitlines(), key=lambda s:s.endswith('^{}')):
        sha, ref = line.split()
        result[ref.removeprefix('refs/tags/').removesuffix('^{}')] = sha
    return result


def github(tag, expected):
    info = json.loads(subprocess.check_output(['gh','api',f'repos/{GH}/releases/tags/{tag}']))
    check(info['target_commitish'] == expected, 'release target does not match tag')
    data = {}
    for name in (ZIP,SUM):
        asset, = [a for a in info['assets'] if a['name']==name and a['state']=='uploaded']
        content = get(f'https://github.com/{GH}/releases/download/{tag}/{name}', binary=True)
        check(asset['size']==len(content) and asset['digest']=='sha256:'+sha256(content).hexdigest(), 'GitHub asset mismatch')
        data[name] = content
    log(f'GitHub {tag} / {expected} / {validate(tag,info,data)}')
    return info, data


def mirror(tag, info, data, write):
    path = '/releases/tags/'+tag
    src = {key:info[key] for key in ('tag_name','name','body','target_commitish')}
    def read():
        r = get(API+path, missing=True)
        if r is not None:
            check(r['prerelease'] is True and r['tag_name']==tag, 'existing release type conflict')
            for key in ('name','body'):
                check(r[key].replace('\r\n','\n').strip()==src[key].replace('\r\n','\n').strip(), 'existing notes differ, refusing to change')
        return r
    r = read()
    if not r:
        if not write:
            log('Gitee '+tag+' 缺少预发行及两个附件')
            return False
        post('/releases',dict(src,prerelease='true'))
        r = read()
        check(r, 'release was not readable after creation')
    files = f"/releases/{int(r['id'])}/attach_files"
    def inventory():
        result = {}
        for a in get(API+files+'?per_page=100'):
            name = a['name']
            if name not in data:
                continue
            check(name not in result and a['size']==len(data[name]), 'duplicate or different attachment')
            result[name] = int(a['id'])
        return result
    def verify(items):
        for name, ident in items.items():
            raw = get(API+files+f'/{ident}/download',binary=True)
            check(raw==data[name], 'Gitee public download differs: '+name)
    existing = inventory()
    verify(existing)
    missing = [k for k in data if k not in existing]
    if missing and not write:
        log(f'Gitee {tag} 缺少 {missing}')
        return False
    for name in missing:
        post(files, {}, (name,data[name]))
    check(read(), 'release missing after upload')
    if missing:
        final = inventory()
        check(set(final)==set(data), 'attachments incomplete')
        verify(final)
    log(f'Gitee {tag} 已回读预发布和说明，两个公开附件逐字节一致')
    return True


def main():
    tag = next(l[4:] for l in Path('.github/release/preview.env').read_text().splitlines() if l.startswith('TAG='))
    check(re.fullmatch(r'v\d+\.\d+\.\d+(?:-preview(?:\.\d+)?|\.\d+-hotfix)',tag), 'invalid tag')
    # A maintenance release cannot change previous mirror releases.
    tags = [tag] if tag.endswith('-hotfix') or '--current-only' in sys.argv else list(dict.fromkeys([*HISTORY,tag]))
    write = '--publish' in sys.argv and bool(os.getenv('GITEE_TOKEN'))
    if not write:
        log('::warning::Gitee 只读检查。写入需在仓库 Actions Secrets 设置 GITEE_TOKEN 并运行镜像任务。')
    gh = refs('github.com',GH)
    gt = refs('gitee.com',GT)
    # The repository mirror owns refs. Wait for propagation, never push or force a tag.
    for delay in (10,20,30,60):
        if not write or all(t in gt for t in tags):
            break
        time.sleep(delay)
        gt = refs('gitee.com',GT)
    for t in tags:
        check(t in gh and gh[t]==gt.get(t), 'missing or divergent Gitee tag: '+t)
    for t in tags:
        info, data = github(t,gh[t])
        mirror(t,info,data,write)


if __name__ == '__main__':
    try:
        main()
    except urllib.error.HTTPError as err:
        sys.exit('Release API or public download returned HTTP '+str(err.code)+'. No overwrite or write retry.')
