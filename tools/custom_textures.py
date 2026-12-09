"""Editable user textures: validate content and paths, without immutable art hashes."""
import configparser
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import struct
import zlib
import sampler_pack

ROOT=Path(__file__).resolve().parents[1]
CACHE=ROOT/'private/settings/custom-textures-cache.json'
KEY=re.compile(r'[0-9a-fA-F]{8}(?:[0-9a-fA-F]{8}){0,2}(?:_[0-7])?')

def _png(data):
    if len(data)>32<<20 or data[:8]!=b'\x89PNG\r\n\x1a\n':raise ValueError('not a supported PNG (32 MiB encoded limit)')
    pos=8;header=None;compressed=bytearray();palette=False;ended=False
    while pos<len(data):
        if pos+12>len(data):raise ValueError('truncated PNG chunk')
        n=struct.unpack_from('>I',data,pos)[0];kind=data[pos+4:pos+8];end=pos+12+n
        if end>len(data):raise ValueError('truncated PNG chunk')
        body=data[pos+8:pos+8+n]
        if zlib.crc32(kind+body)&0xffffffff!=struct.unpack_from('>I',data,pos+8+n)[0]:raise ValueError('PNG CRC mismatch')
        if header is None and kind!=b'IHDR':raise ValueError('PNG must begin with IHDR')
        if kind==b'IHDR':
            if header is not None or n!=13:raise ValueError('invalid PNG header')
            header=struct.unpack('>IIBBBBB',body);w,h,depth,color,comp,filt,interlace=header
            allowed={0:(1,2,4,8,16),2:(8,16),3:(1,2,4,8),4:(8,16),6:(8,16)}
            if not(1<=w<=4096 and 1<=h<=4096) or depth not in allowed.get(color,()) or comp or filt or interlace>1:
                raise ValueError('unsupported PNG dimensions or pixel format (maximum 4096 per side)')
        elif kind==b'PLTE':
            if palette or compressed or not n or n%3 or n>768:raise ValueError('invalid PNG palette')
            palette=True
        elif kind==b'IDAT':compressed.extend(body)
        elif kind==b'IEND':
            if n or end!=len(data):raise ValueError('invalid PNG end')
            ended=True;break
        elif kind and not(kind[0]&32) and kind!=b'tRNS':raise ValueError('unsupported critical PNG chunk')
        pos=end
    if not ended or not compressed or (color==3 and not palette):raise ValueError('incomplete PNG')
    channels={0:1,2:3,3:1,4:2,6:4}[color]
    passes=((0,0,1,1),) if not interlace else ((0,0,8,8),(4,0,8,8),(0,4,4,8),(2,0,4,4),(0,2,2,4),(1,0,2,2),(0,1,1,2))
    rows=[]
    for x,y,dx,dy in passes:
        pw=max(0,(w-x+dx-1)//dx);ph=max(0,(h-y+dy-1)//dy)
        if pw and ph:rows.extend([1+(pw*channels*depth+7)//8]*ph)
    expected=sum(rows);decoder=zlib.decompressobj()
    try:raw=decoder.decompress(compressed,expected+1)
    except zlib.error as error:raise ValueError('invalid PNG image compression') from error
    if len(raw)!=expected or not decoder.eof or decoder.unused_data or decoder.unconsumed_tail:raise ValueError('PNG image data has the wrong size')
    offset=0
    for size in rows:
        if raw[offset]>4:raise ValueError('invalid PNG row filter')
        offset+=size
    return w,h

def verify(folder,cache_path=CACHE):
    folder=Path(folder).resolve();ini_path=folder/'textures.ini'
    if not folder.is_dir() or not ini_path.is_file():raise ValueError('Custom textures: put textures.ini and its PNG files in '+str(folder))
    if not ini_path.resolve().is_relative_to(folder) or ini_path.stat().st_size>4<<20:raise ValueError('Custom textures.ini leaves its folder or exceeds 4 MiB')
    data=ini_path.read_bytes();ini=configparser.ConfigParser(interpolation=None,strict=True)
    try:ini.read_string(data.decode('utf-8-sig'))
    except (configparser.Error,UnicodeError) as error:raise ValueError('Custom textures.ini: '+str(error)) from error
    supported={'options','games','hashes','hashranges','reducehashranges','filtering','indexed'}
    if set(ini.sections())-supported:raise ValueError('Custom textures.ini has unsupported sections: '+', '.join(sorted(set(ini.sections())-supported)))
    if ini.get('options','hash',fallback='quick').lower() not in ('quick','xxh32','xxh64'):raise ValueError('Custom textures require quick, xxh32 or xxh64 hashes')
    if ini.has_section('games') and ini['games'] and 'npjh50503' not in ini['games']:raise ValueError('Custom texture pack does not list Lord of Apocalypse (NPJH50503)')
    files=set();mappings=0
    for key,value in ini.items('hashes') if ini.has_section('hashes') else ():
        if not KEY.fullmatch(key):raise ValueError('Invalid custom texture hash: '+key)
        # An empty mapping deliberately leaves this texture original.
        if value.strip():files.add(value.strip().replace('\\','/'));mappings+=1
    for path in folder.glob('*.png'):
        if KEY.fullmatch(path.stem):files.add(path.name);mappings+=1
    if not files:raise ValueError('Custom textures.ini has no PNG replacements; add [hashes] mappings or hash-named PNG files')
    if len(files)>65536 or mappings>65536:raise ValueError('Custom texture pack exceeds 65536 replacements')
    old={}
    if cache_path is not None:
        try:
            saved=json.loads(Path(cache_path).read_text())
            if isinstance(saved,dict) and saved.get('version')==1 and saved.get('folder')==str(folder) and isinstance(saved.get('files'),dict):old=saved['files']
        except (OSError,ValueError):pass
    current={};reused=0
    for name in sorted(files):
        relative=PurePosixPath(name)
        if relative.is_absolute() or '..' in relative.parts or ':' in name or relative.suffix.lower()!='.png':raise ValueError('Custom PNG path must stay within the pack: '+name)
        path=(folder/name).resolve()
        if not path.is_relative_to(folder) or not path.is_file():raise ValueError('Custom PNG missing or outside the pack: '+name)
        before=path.stat();stamp=[before.st_size,before.st_mtime_ns,before.st_ctime_ns]
        if before.st_size>32<<20:raise ValueError('Custom PNG exceeds 32 MiB: '+name)
        cached=old.get(name,{})
        if isinstance(cached,dict) and cached.get('stamp')==stamp and type(cached.get('width')) is int and type(cached.get('height')) is int and 1<=cached['width']<=4096 and 1<=cached['height']<=4096 and re.fullmatch('[0-9a-f]{64}',str(cached.get('sha256',''))):current[name]=cached;reused+=1;continue
        payload=path.read_bytes()
        try:w,h=_png(payload)
        except ValueError as error:raise ValueError('Custom PNG '+name+': '+str(error)) from error
        after=path.stat()
        if stamp!=[after.st_size,after.st_mtime_ns,after.st_ctime_ns]:raise ValueError('Custom PNG changed during validation; retry: '+name)
        current[name]=dict(stamp=stamp,width=w,height=h,sha256=hashlib.sha256(payload).hexdigest())
    namespace=None;manifest=folder/'sample.json'
    if manifest.is_file():
        if not manifest.resolve().is_relative_to(folder) or manifest.stat().st_size>16<<20:raise ValueError('Custom pack sample.json leaves its folder or exceeds 16 MiB')
        metadata=json.loads(manifest.read_text(encoding='utf-8-sig'))
        if not isinstance(metadata,dict):raise ValueError('Custom pack sample.json must be an object')
        namespace=sampler_pack.validate(metadata.get('sampler_namespace'))
    if cache_path is not None:
        from settings_bridge import atomic_json
        cache_path=Path(cache_path);cache_path.parent.mkdir(parents=True,exist_ok=True)
        atomic_json(cache_path,dict(version=1,folder=str(folder),files=current))
    return dict(folder=str(folder),scope='editable-custom-texture-pack',images=len(files),mappings=mappings,
                reused=reused,validated=len(files)-reused,ini_sha256=hashlib.sha256(data).hexdigest(),
                sampler_namespace=namespace,complete_hd_pack=False,textures=[])
