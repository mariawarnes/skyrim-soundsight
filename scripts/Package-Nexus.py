"""Create separate Nexus runtime, corresponding-source and offline-helper archives.

Requires an already compiled build and the local dependency source checkouts.
This does not upload, scan, sign or publish anything.
"""
import argparse
import hashlib
import json
import subprocess
import uuid
import zipfile
from pathlib import Path

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--build',default='build-native')
parser.add_argument('--cmake',default='cmake')
parser.add_argument('--vcpkg-root',required=True)
args=parser.parse_args()
root=Path(__file__).resolve().parents[1]
version=json.loads((root/'vcpkg.json').read_text())['version-semver']
out=root/'dist'/f'SoundSight-{version}-Nexus';out.mkdir(parents=True,exist_ok=True)
stage=root/'dist'/('nexus-stage-'+uuid.uuid4().hex)
subprocess.run([args.cmake,'--install',str(root/args.build),'--config','Release','--component','DSI','--prefix',str(stage)],check=True,stdout=subprocess.DEVNULL)
# CommonLibSSE-NG's CMakeLists lists .clang-format as a source; without it the source archive cannot build.
keep_dotfiles={'.clang-format'}
def tree(path,prefix,source_only=False):
    entries=[]
    banned={'.exe','.dll','.lib','.pdb','.obj','.o','.a','.so','.zip','.7z','.rar','.bsa','.swf'}
    for p in sorted(path.rglob('*')):
        rel=p.relative_to(path)
        if not p.is_file() or any((part.startswith('.') and part not in keep_dotfiles) or part in ('__pycache__','build','node_modules') for part in rel.parts):continue
        if p.suffix=='.pyc' or (source_only and p.suffix.lower() in banned):continue
        entries.append((p,(Path(prefix)/rel).as_posix()))
    return entries
def archive(name,files):
    names=set()
    with zipfile.ZipFile(out/name,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for file,target in files:
            assert not target.startswith(('/','\\')) and ':' not in target and '..' not in Path(target).parts,target
            assert target not in names,target
            names.add(target);z.write(file,target)
    return out/name
runtime=tree(stage/'SKSE','SKSE')+tree(stage/'licenses','licenses')
runtime += [(root/'docs/release/README-user.md','SoundSight-README.md'),(root/'docs/release/CHANGELOG.md','CHANGELOG.md'),(root/'LICENSE','LICENSE'),(root/'COPYING','COPYING')]
allowed={'.dll','.ini','.tsv','.md','.txt',''}
assert all(Path(target).suffix.lower() in allowed for _,target in runtime)
assert sum(Path(target).suffix.lower()=='.dll' for _,target in runtime)==1
main=archive(f'SoundSight-{version}.zip',runtime)

source=[];prefix=f'SoundSight-{version}-Source'
for folder in ('src','include','tests','config','scripts','docs','assets','third_party'):
    source+=tree(root/folder,f'{prefix}/{folder}',source_only=True)
for name in ('CMakeLists.txt','vcpkg.json','README.md','LICENSE','COPYING','VALIDATION.md'):
    source.append((root/name,f'{prefix}/{name}'))
dependencies={name:(root/'extern'/name if (root/'extern'/name).is_dir() else root/'vendor'/name) for name in ('CommonLibSSE-NG','imgui')}
vcpkg=Path(args.vcpkg_root).resolve()
for name in ('fmt','spdlog','rapidcsv','directxmath','directxtk'):
    candidates=sorted((vcpkg/'buildtrees'/name/'src').glob('*.clean'))
    if len(candidates)!=1:raise RuntimeError(f'Expected one exact built source for {name}, got {candidates}')
    dependencies[name]=candidates[0]
    source+=tree(vcpkg/'ports'/name,f'{prefix}/vendor/vcpkg-ports/{name}',source_only=True)
for name,path in dependencies.items():
    if not path.is_dir():raise RuntimeError(f'Missing dependency source: {path}')
    source+=tree(path,f'{prefix}/vendor/{name}',source_only=True)
source+=tree(stage/'licenses',f'{prefix}/licenses')
source.append((root/'docs/release/SOURCE-BUILD.md',f'{prefix}/SOURCE-BUILD.md'))
sources=archive(f'SoundSight-{version}-Source.zip',source)
helper=archive(f'SoundSight-{version}-Native-Icon-Setup.zip',[
    (root/'scripts/Prepare-NativeIcons-Offline.ps1','Prepare-NativeIcons-Offline.ps1'),
    (root/'scripts/prepare-native-icons-linux.py','prepare-native-icons-linux.py'),
    (root/'docs/release/Native-icons.md','README.md'),(root/'LICENSE','LICENSE'),(root/'COPYING','COPYING')])

for name in ('UPLOAD-GUIDE.md','Nexus-description.bbcode.txt','CHANGELOG.md'):
    (out/name).write_bytes((root/'docs/release'/name).read_bytes())
hashes=[];manifest={}
for path in (main,sources,helper):
    digest=hashlib.sha256(path.read_bytes()).hexdigest();hashes.append(f'{digest}  {path.name}')
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        manifest[path.name]={'sha256':digest,'size':path.stat().st_size,'files':[
            {'path':n,'size':z.getinfo(n).file_size,'sha256':hashlib.sha256(z.read(n)).hexdigest()} for n in z.namelist()]}
(out/'SHA256SUMS.txt').write_text('\n'.join(hashes)+'\n')
(out/'FILE-MANIFEST.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(json.dumps({'release_directory':str(out),'archives':[{'name':p.name,'bytes':p.stat().st_size} for p in (main,sources,helper)]},indent=2))
