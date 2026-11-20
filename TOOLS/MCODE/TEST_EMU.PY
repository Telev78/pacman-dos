import random, struct
class CPU:
    def __init__(s):
        s.m=bytearray(1<<20); s.r={'ax':0,'bx':0,'cx':0,'dx':0,'si':0,'di':0,'bp':0,'sp':0,'ds':0,'es':0,'ss':0,'cs':0}; s.zf=0
    def lin(s,seg,off): return ((seg<<4)+(off&0xFFFF))&0xFFFFF
    def rb(s,seg,off): return s.m[s.lin(seg,off)]
    def wb(s,seg,off,v): s.m[s.lin(seg,off)]=v&0xFF
    def rw(s,seg,off): return s.rb(seg,off)|(s.rb(seg,off+1)<<8)
    def ww(s,seg,off,v): s.wb(seg,off,v); s.wb(seg,off+1,v>>8)
    def push(s,v): s.r['sp']=(s.r['sp']-2)&0xFFFF; s.ww(s.r['ss'],s.r['sp'],v)
    def pop(s): v=s.rw(s.r['ss'],s.r['sp']); s.r['sp']=(s.r['sp']+2)&0xFFFF; return v
    def run(s,code,codeseg,max_steps=10_000_000):
        r=s.r; ip=0; steps=0
        s.code=code
        def fb(): 
            nonlocal ip
            v=code[ip]; ip+=1; return v
        def rel(): 
            v=fb(); return v-256 if v>=128 else v
        while True:
            steps+=1
            assert steps<max_steps
            op=fb()
            if op==0x55: s.push(r['bp'])
            elif op==0x89:
                assert fb()==0xE5; r['bp']=r['sp']
            elif op==0x1E: s.push(r['ds'])
            elif op==0x56: s.push(r['si'])
            elif op==0x57: s.push(r['di'])
            elif op==0xFC: pass
            elif op==0xC5:
                assert fb()==0x76; d=fb(); a=(r['bp']+d)&0xFFFF
                r['si']=s.rw(r['ss'],a); r['ds']=s.rw(r['ss'],a+2)
            elif op==0xB8: r['ax']=fb()|(fb()<<8)
            elif op==0x8E:
                m=fb()
                if m==0xC0: r['es']=r['ax']
                elif m==0xD8: r['ds']=r['ax']
                else: raise Exception('8E %x'%m)
            elif op==0x8B:
                m=fb(); d=fb(); a=(r['bp']+d)&0xFFFF; v=s.rw(r['ss'],a)
                reg={0x7E:'di',0x56:'dx',0x4E:'cx',0x76:'si'}[m]; r[reg]=v
            elif op==0xAC:
                r['ax']=(r['ax']&0xFF00)|s.rb(r['ds'],r['si']); r['si']=(r['si']+1)&0xFFFF
            elif op==0x83:
                assert fb()==0xC6; r['si']=(r['si']+fb())&0xFFFF
            elif op==0x08:
                assert fb()==0xC0; s.zf=1 if (r['ax']&0xFF)==0 else 0
            elif op==0x74:
                d=rel(); 
                if s.zf: ip+=d
            elif op==0x75:
                d=rel()
                if not s.zf: ip+=d
            elif op==0xAA: s.wb(r['es'],r['di'],r['ax']&0xFF); r['di']=(r['di']+1)&0xFFFF
            elif op==0xE2:
                d=rel(); r['cx']=(r['cx']-1)&0xFFFF
                if r['cx']!=0: ip+=d
            elif op==0xEB: d=rel(); ip+=d
            elif op==0x47: r['di']=(r['di']+1)&0xFFFF
            elif op==0x5F: r['di']=s.pop()
            elif op==0x5E: r['si']=s.pop()
            elif op==0x03:
                m=fb(); d=fb(); v=s.rw(r['ss'],(r['bp']+d)&0xFFFF)
                if m==0x76: r['si']=(r['si']+v)&0xFFFF
                elif m==0x7E: r['di']=(r['di']+v)&0xFFFF
                else: raise Exception
            elif op==0x4A:
                r['dx']=(r['dx']-1)&0xFFFF; s.zf=1 if r['dx']==0 else 0
            elif op==0x1F: r['ds']=s.pop()
            elif op==0x5D: r['bp']=s.pop()
            elif op==0xF3:
                assert fb()==0xA4
                while r['cx']:
                    s.wb(r['es'],r['di'],s.rb(r['ds'],r['si'])); r['si']=(r['si']+1)&0xFFFF; r['di']=(r['di']+1)&0xFFFF; r['cx']-=1
            elif op==0xCB:
                s.pop(); s.pop(); return
            else: raise Exception('opcode %02x at %d'%(op,ip-1))

def call(cpu,code,args):
    r=cpu.r; r['ss']=0x5000; r['sp']=0xF000; r['bp']=0x1234; r['ds']=0x2222; r['es']=0x3333; r['si']=0x1111; r['di']=0x2222
    for a in reversed(args):
        for w in ([a&0xFFFF,(a>>16)&0xFFFF] if isinstance(a,tuple)==False and a>0xFFFF else [a]): pass
    # args: list of 16-bit words in order
    for w in reversed(args): cpu.push(w&0xFFFF)
    cpu.push(0xBEEF); cpu.push(0xCAFE)      # retf : cs, ip (ip en dernier => plus bas)
    sp0=r['sp']
    cpu.run(code,0)
    assert r['sp']==(sp0+4)&0xFFFF
    return

plane=open('plane.bin','rb').read(); latch=open('latch.bin','rb').read()
random.seed(5)
bad=0
for it in range(3000):
    cpu=CPU()
    n=random.randint(1,12); rows=random.randint(1,20); sstride=random.randint(4*n,4*n+9); vstride=random.choice([90,56,n+3,100])
    sseg=0x3000; soff=random.randint(0,3000); vofs=random.randint(0,3000)
    for i in range(0x1000*2): cpu.m[cpu.lin(sseg,i)]=0 if random.random()<0.35 else random.randint(1,255)
    for i in range(0x20000): cpu.m[0xA0000+i]=0x55
    ref=bytearray(cpu.m)
    for r_ in range(rows):
        for k in range(n):
            c=ref[cpu.lin(sseg,soff+r_*sstride+4*k)]
            if c: ref[0xA0000+((vofs+r_*vstride+k)&0xFFFF)]=c
    call(cpu,plane,[soff,sseg,vofs,n,rows,sstride,vstride])
    r=cpu.r
    ok = cpu.m[0xA0000:0xB0000]==ref[0xA0000:0xB0000] and r['ds']==0x2222 and r['si']==0x1111 and r['di']==0x2222 and r['bp']==0x1234
    if not ok:
        bad+=1
        if bad<4: print('PLANE FAIL',it,n,rows,sstride,vstride)
print('plane bad',bad)
bad=0
for it in range(600):
    cpu=CPU()
    w=random.randint(1,12); h=random.randint(1,20); ss=random.choice([56,90,w+2]); ds_=random.choice([90,56,w+5])
    src=random.randint(0,3000); dst=random.randint(8000,12000)
    cpu.m[0xA0000:0xA0000+0x20000]=random.randbytes(0x20000)
    ref=bytearray(cpu.m)
    for r_ in range(h):
        for k in range(w):
            ref[0xA0000+((dst+r_*ds_+k)&0xFFFF)]=ref[0xA0000+((src+r_*ss+k)&0xFFFF)]
    # attention: le vrai materiel copie sequentiellement ; la reference sequentielle est equivalente (zones sans recouvrement)
    call(cpu,latch,[dst,src,ss,ds_,w,h])
    r=cpu.r
    ok = cpu.m[0xA0000:0xB0000]==ref[0xA0000:0xB0000] and r['ds']==0x2222 and r['si']==0x1111 and r['di']==0x2222 and r['bp']==0x1234
    if not ok:
        bad+=1
        if bad<4: print('LATCH FAIL',it,w,h,ss,ds_,src,dst)
print('latch bad',bad)
