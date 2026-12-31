# SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
import ctypes as C,json
L=C.CDLL('./libpdtext-native.dylib'); CB=C.CFUNCTYPE(C.c_int,C.c_size_t,C.c_size_t,C.c_uint,C.c_void_p)
L.pd_enumerate_tokens.argtypes=[C.POINTER(C.c_uint16),C.c_size_t,C.c_int,C.c_size_t,C.c_size_t,C.c_char_p,CB,C.c_void_p];L.pd_enumerate_tokens.restype=C.c_int
r=json.load(open('reference.json'))
match_ranges=match_attrs=match_query=0
for s in r['samples']:
    raw=s['text'].encode('utf-16le'); n=len(raw)//2; a=(C.c_uint16*n).from_buffer_copy(raw)
    def run(start,length):
        out=[]
        @CB
        def cb(i,k,flags,ctx):out.append({'location':i,'length':k,'attributes':flags});return 0
        result=L.pd_enumerate_tokens(a,n,s['unit'],start,length,s['language'].encode(),cb,None)
        assert result==0,(s['name'],s['unit'],result)
        return out
    def ranges(tokens):return [(t['location'],t['length']) for t in tokens]
    all=run(0,n); query=run(s['queryLocation'],s['queryLength'])
    ra=ranges(all)==ranges(s['all']); at=all==s['all']; qu=ranges(query)==ranges(s['intersecting'])
    match_ranges+=ra; match_attrs+=at; match_query+=qu
    if not (at and qu):print(s['name'],s['unit'],'ranges',ra,'flags',at,'query',qu,'native',s['all'],'pd',all)
print('TOTAL',len(r['samples']),'range matches',match_ranges,'full attributes matches',match_attrs,'query matches',match_query)
