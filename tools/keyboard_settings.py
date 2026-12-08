"""Persistent keyboard/mouse bindings, merged with the existing controller profile."""
import json
from pathlib import Path
import graphics_settings
from settings_bridge import atomic_json
ROOT=Path(__file__).resolve().parents[1]
SETTINGS=ROOT/'private/settings/keyboard.json'
KEYS={int(k):v for k,v in json.loads((ROOT/'config/keyboard-keycodes.json').read_text()).items()}
ACTIONS=('cross','circle','square','triangle','ltrigger','rtrigger','start','select','up','down','left','right','stick_up','stick_down','stick_left','stick_right')
LABELS=('Cross','Circle','Square','Triangle','L shoulder','R shoulder','Start','Select','D-pad up','D-pad down','D-pad left','D-pad right','Move forward','Move backward','Move left','Move right')
BINDINGS=32;COUNT=35
def defaults():
    primary=(27,29,4,22,20,26,40,225,82,81,80,79,12,14,13,15)
    result=[n for key in primary for n in (key,0)];result[15]=229
    return result+[1,2,0] # mouse camera, sensitivity, invert Y
def validate(codes):
    if not isinstance(codes,list) or len(codes)!=COUNT or any(type(n)is not int for n in codes):raise ValueError('Invalid keyboard/mouse choices')
    if any(n not in KEYS for n in codes[:BINDINGS]) or codes[32] not in (0,1) or not 0<=codes[33]<=4 or codes[34] not in (0,1):raise ValueError('Unsupported keyboard/mouse binding')
    used={}
    for i,key in enumerate(codes[:BINDINGS]):
        if key and key in used and used[key]!=i//2:raise ValueError('A key cannot drive two different actions')
        if key:used[key]=i//2
    return list(codes)
def load(path=SETTINGS):
    if not path.exists():return defaults()
    value=json.loads(path.read_text())
    if set(value)!={'schema','codes'} or value['schema']!=1:raise ValueError('Unsupported keyboard settings schema')
    return validate(value['codes'])
def assign(codes,index,key):
    codes=validate(codes)
    if type(index)is not int or not 0<=index<BINDINGS or type(key)is not int or key not in KEYS:raise ValueError('Unsupported key assignment')
    if key:
        for i in range(BINDINGS):
            if codes[i]==key:codes[i]=0
    codes[index]=key;return validate(codes)
def merge(profile,codes=None):
    codes=validate(load() if codes is None else codes)
    profile['keyboard_bindings']=[dict(control=name,primary=KEYS[codes[i*2]],secondary=KEYS[codes[i*2+1]]) for i,name in enumerate(ACTIONS)]
    # Mouse movement drives the title's orbit seam, never the PSP movement nub.
    profile.pop('aim',None);return profile
def save(codes,path=SETTINGS,profile_path=None):
    import controller_settings
    profile_path=controller_settings.PROFILE if profile_path is None else Path(profile_path)
    codes=validate(codes)
    with graphics_settings.preference_lock(profile_path):
        path.parent.mkdir(parents=True,exist_ok=True);profile_path.parent.mkdir(parents=True,exist_ok=True)
        value=json.loads(profile_path.read_text()) if profile_path.exists() else controller_settings.profile()
        if not isinstance(value,dict) or value.get('schema_version')!=6:raise ValueError('Unsupported active input profile')
        value=merge(value,codes)
        atomic_json(profile_path,value);atomic_json(path,dict(schema=1,codes=codes))
    return codes
class Bridge:
    def __init__(self,folder,preferences=SETTINGS,profile_path=None):
        self.folder=Path(folder);self.preferences=Path(preferences);self.profile_path=profile_path;self.sequence=0
    def environment(self):return dict(LOA_KEYBOARD_CODES=' '.join(map(str,load(self.preferences))))
    def poll(self):
        path=self.folder/'keyboard-request.json'
        if not path.exists():return
        try:
            value=json.loads(path.read_text());seq=value['sequence']
            if type(seq)is not int or not 1<=seq<=1000000:raise ValueError('Invalid keyboard sequence')
            if seq<=self.sequence:return
            self.sequence=seq
            if set(value)!={'sequence','codes'}:raise ValueError('Invalid keyboard request')
            save(value['codes'],self.preferences,self.profile_path)
            atomic_json(self.folder/'keyboard-ack.json',dict(sequence=seq,ok=True))
        except (OSError,ValueError,TypeError,KeyError) as error:
            (self.folder/'keyboard-error.txt').write_text(str(error)+'\n')
            atomic_json(self.folder/'keyboard-ack.json',dict(sequence=self.sequence,ok=False))
