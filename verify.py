import sys, pathlib,re
P=pathlib.Path
sdk=P(sys.argv[1]).resolve()
sys.path.insert(0,str(sdk/'tools/kennel'))
import reloc
p=reloc.parse(P('qatsi.knl').read_bytes())
exports=set(re.findall(r'"(_[a-zA-Z0-9_]+)"',(sdk/'synth_sdk/kennel/kn_exports.c').read_text()))
assert set(p['imports'])<=exports
assert p['type_name']=='qatsi' and p['kind']==3
for base in [0x1000000,0x1200000]:
 reloc.relocate(p,base,{n:0x1800000+4*i for i,n in enumerate(p['imports'])},stubs=True)
print('Validated KNPL, CRC, imports and relocation against test addresses',p['imports'])
