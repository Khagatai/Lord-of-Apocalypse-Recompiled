"""Persistent host output volume; independent of the game's own channel volumes."""
import json, os, tempfile
from pathlib import Path
DEFAULT = 100

def validate(value):
    if not isinstance(value,dict) or set(value)!={'schema','volume'} or type(value['schema']) is not int or value['schema']!=1:
        raise ValueError('Invalid audio settings format')
    n=value['volume']
    if type(n) is not int or not 0<=n<=100:
        raise ValueError('Master volume must be an integer from 0 to 100')
    return n

def load(path):
    path=Path(path)
    return validate(json.loads(path.read_text(encoding='utf-8'))) if path.exists() else DEFAULT

def save(volume,path):
    validate(dict(schema=1,volume=volume));path=Path(path);path.parent.mkdir(parents=True,exist_ok=True)
    temporary=None
    try:
        with tempfile.NamedTemporaryFile('w',encoding='utf-8',dir=path.parent,delete=False) as stream:
            temporary=Path(stream.name);json.dump(dict(schema=1,volume=volume),stream);stream.flush();os.fsync(stream.fileno())
        os.replace(temporary,path)
    finally:
        if temporary:temporary.unlink(missing_ok=True)
