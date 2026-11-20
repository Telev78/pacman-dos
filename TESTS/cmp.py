import subprocess, sys
sys.path.insert(0,'.')
import dotnet_port as P
def run_py(level,dots,script,ticks,eatk=0,ad=0,powk=0):
    s=P.Sim(level,dots)
    if ad: s.useg=True
    full=bool(eatk or powk)
    if not full:
        for i in (1,2,3): s.g[i].phase='X'
    out=[]
    for t in range(ticks):
        if script==0: px,py,pd=112,188,P.LEFT
        elif script==1:
            px=8*(2+((t//60)%24))+4; py=29*8+4; pd=P.LEFT if (t//60)%2 else P.RIGHT
        else:
            g=s.g[(t//300+1)%4]; px=P.tile(g.X)*8+4; py=(P.tile(g.Y)-3)*8+4; pd=P.LEFT
        s.px=px-4; s.py=py-4+24; s.pdir=pd
        power=bool(powk and t%powk==powk-1)
        eat=power or bool(eatk and t%eatk==eatk-1)
        ev=s.step(eat,power) if full else (s.step(False) and None)
        for gi,g in enumerate(s.g):
            out.append((t,gi,g.X+4,g.Y+4-24,g.dir,g.phase,int(g.fr)))
        if ev:
            out.append(('EV',t)+tuple(ev))
            if 'X' in ev: break
    return out
def run_cpp(level,dots,script,ticks,eatk=0,ad=0,powk=0):
    r=subprocess.run(['./trace',str(level),str(dots),str(script),str(ticks),str(eatk),str(ad),str(powk)],capture_output=True,text=True).stdout.split('\n')
    out=[]
    for l in r:
        if not l: continue
        a=l.split()
        if a[0]=='EV': out.append(('EV',int(a[1]))+tuple(a[2:]))
        else: out.append((int(a[0]),int(a[1]),int(a[2]),int(a[3]),int(a[4]),a[5],int(a[6])))
    return out
def same(x,y):
    if x==y: return True
    if x[0]=='EV' or y[0]=='EV': return False
    return x[:2]==y[:2] and abs(x[2]-y[2])<=1 and abs(x[3]-y[3])<=1 and x[5:]==y[5:] and x[4]==y[4]
tot_fail=0
for tup in [(1,244,0,6000),(1,244,1,6000,5,0),(1,244,1,6000,40,0),(1,244,1,5000,9,1),(1,244,1,3000,300,0),(2,244,1,4000,7,0),(3,244,1,4000,200,1),(5,244,1,1200,150,0),
            (1,244,1,8000,0,0,1200),(1,244,1,8000,7,0,900),(2,244,1,8000,11,0,700),(5,244,1,6000,13,0,500),(1,20,1,6000,9,0,800),(9,244,1,6000,9,0,600),
            (1,244,2,3000,9,0,200),(1,244,2,3000,9,0,60),(1,244,2,3000,5,1,130),(3,244,2,3000,7,0,90),(1,244,2,6000,0,0,301),(2,244,2,6000,13,0,150),(5,244,2,4000,9,0,100),(21,244,2,3000,7,0,200)]:
    level,dots,script,ticks=tup[:4]; ex=tup[4:]
    a=run_py(level,dots,script,ticks,*ex); b=run_cpp(level,dots,script,ticks,*ex)
    n=min(len(a),len(b)); first=None; nev=sum(1 for z in a if z[0]=='EV')
    for i in range(n):
        if same(a[i],b[i]): continue   # tolerance : quantisation 1/4096 vs float32
        first=i; break
    if first is None and len(a)==len(b): print('niveau',level,'gommes',dots,'script',script,ex,':',len(a),'lignes identiques,',nev,'evenements')
    else:
        tot_fail+=1; i=first if first is not None else n
        print('DIFF niveau',level,'gommes',dots,'script',script,ex,'ligne',i,'.NET',a[i],'C++',b[i] if i<len(b) else None)
sys.exit(tot_fail)
