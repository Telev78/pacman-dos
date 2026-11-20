# Port litteral (coordonnees .NET : coin haut-gauche, grille 28x36) de Ghost.cs / Blinky..Clyde / WaveScheduler
# pour le mode sans Frightened. Sert a verifier le port C++ tick par tick.
import sys, numpy as np
f32=np.float32
import os
lines=open(os.environ.get('PACMAN_MAZE','original_maze.txt')).read().split('\n')
GRID=[[int(v) for v in lines[r].split(',')] for r in range(36)]
WALL,DOOR=1,4
UP,LEFT,DOWN,RIGHT,NONE=1,2,3,4,0
def opp(d): return {UP:DOWN,DOWN:UP,LEFT:RIGHT,RIGHT:LEFT}.get(d,NONE)
def dx(d): return -1 if d==LEFT else (1 if d==RIGHT else 0)
def dy(d): return -1 if d==UP else (1 if d==DOWN else 0)
def tile(p): return (int(np.floor((p+4)/8)))
def aligned(x,y): return x%8==0 and y%8==0
BASE=f32(1.25)
def specs(level):
    s={}
    if level==1: s.update(g=.75,t=.40)
    elif level<=4: s.update(g=.85,t=.45)
    else: s.update(g=.95,t=.50)
    s['g']=f32(s['g'])*BASE; s['t']=f32(s['t'])*BASE
    if level==1: e1,e2=.80,.85
    elif level<=4: e1,e2=.90,.95
    else: e1,e2=1.00,1.05
    s['e1s']=f32(e1)*BASE; s['e2s']=f32(e2)*BASE
    d=20 if level==1 else 30 if level==2 else 40 if level<=5 else 50
    s['e1d']=d; s['e2d']=d//2
    s['gf']=f32(.50 if level==1 else .55 if level<=4 else .60)*BASE
    s['fsecs']=[6,5,4,3,2,5,2,2,1,5,2,1,1,3,1,1,0,1,0,0,0][min(level,21)-1]
    return s
W1=[7,20,7,20,5,20,5]; W24=[7,20,7,20,5,1033,0]; W5=[5,20,5,20,5,1037,0]
def wavedur(level,i):
    if i>=7: return 10**9
    sec=(W1 if level==1 else W24 if level<=4 else W5)[i]
    return 1 if sec==0 else sec*60
SCAT={0:(25,0),1:(2,0),2:(27,34),3:(0,34)}
class Random:   # System.Random(seed) de .NET (Knuth)
    MBIG=2147483647
    def __init__(s,seed):
        sa=[0]*56
        mj=161803398-abs(seed); sa[55]=mj; mk=1
        for i in range(1,55):
            ii=(21*i)%55; sa[ii]=mk; mk=mj-mk
            if mk<0: mk+=s.MBIG
            mj=sa[ii]
        for k in range(1,5):
            for i in range(1,56):
                sa[i]-=sa[1+(i+30)%55]
                if sa[i]<0: sa[i]+=s.MBIG
        s.sa=sa; s.a=0; s.b=21
    def sample_int(s):
        s.a+=1
        if s.a>=56: s.a=1
        s.b+=1
        if s.b>=56: s.b=1
        r=s.sa[s.a]-s.sa[s.b]
        if r==s.MBIG: r-=1
        if r<0: r+=s.MBIG
        s.sa[s.a]=r; return r
    def next04(s):
        return int((s.sample_int()*(1.0/s.MBIG))*4)
class Ghost:
    def __init__(s,t,x,y,phase,d,bob):
        s.t=t; s.X=x; s.Y=y; s.initY=y; s.phase=phase; s.dir=d; s.bob=bob; s.mode='S'; s.acc=f32(0); s.rev=False; s.fr=False
class Sim:
    def __init__(s,level,dots):
        s.level=level; s.dots=dots; s.sp=specs(level)
        # Blinky (14,14) X-=4 ; Pinky (14,16)+X-4,Y+8 ; Inky (12,16) ; Clyde (16,16)
        s.g=[Ghost(0,14*8-4,14*8,'A',LEFT,1),
             Ghost(1,14*8-4,16*8+8,'H',DOWN,1),
             Ghost(2,12*8-4,16*8+8,'H',UP,-1),
             Ghost(3,16*8-4,16*8+8,'H',UP,-1)]
        s.wave=0; s.timer=0; s.mode='S'; s.elroy=0
        s.px=0; s.py=0; s.pdir=LEFT
        s.cnt=[0,0,0]; s.lim=[0,30 if level==1 else 0,60 if level==1 else 50 if level==2 else 0]
        s.useg=False; s.gc=0; s.idle=0
        s.rng=Random(1); s.frt=0; s.ge=0; s.freeze=0; s.eaten=None; s.points=0
    def pref(s):
        for i in (1,2,3):
            if s.g[i].phase=='H': return i
        return -1
    def house_update(s):
        if not s.useg and not any(g.phase=='X' for g in s.g):
            k=s.pref()
            if k>0 and s.cnt[k-1]>=s.lim[k-1]: s.g[k].phase='X'
        k=s.pref()
        if k<0: s.idle=0; return
        s.idle+=1
        if s.idle>=(4 if s.level<5 else 3)*60:
            s.idle=0; s.g[k].phase='X'
    def on_dot(s):
        s.idle=0
        if s.useg:
            s.gc+=1
            if s.gc==7 and s.g[1].phase=='H': s.g[1].phase='X'
            if s.gc==17 and s.g[2].phase=='H': s.g[2].phase='X'
            if s.gc==32 and s.g[3].phase=='H': s.g[3].phase='X'; s.useg=False; s.gc=0
        else:
            k=s.pref()
            if k>0: s.cnt[k-1]+=1
    def waves_all(s):
        if s.frt>0: return
        if s.wave>=7: return
        s.timer+=1
        if s.timer<wavedur(s.level,s.wave): return
        s.wave+=1; s.timer=0
        nm='S' if s.wave%2==0 else 'C'
        if nm==s.mode: return
        s.mode=nm
        for g in s.g:
            if g.phase=='A': g.mode=nm
            if g.phase in 'AHX': g.rev=True
    def chase(s,g):
        ptx,pty=tile(s.px),tile(s.py)
        if g.t==0: return (ptx,pty)
        if g.t==1:
            x,y=ptx,pty
            if s.pdir==UP: y-=4; x-=4
            elif s.pdir==DOWN: y+=4
            elif s.pdir==LEFT: x-=4
            elif s.pdir==RIGHT: x+=4
            return (x,y)
        if g.t==2:
            x,y=ptx,pty
            if s.pdir==UP: y-=2; x-=2
            elif s.pdir==DOWN: y+=2
            elif s.pdir==LEFT: x-=2
            elif s.pdir==RIGHT: x+=2
            b=s.g[0]; bx,by=tile(b.X),tile(b.Y)
            return (bx+(x-bx)*2, by+(y-by)*2)
        ddx=tile(g.X)-ptx; ddy=tile(g.Y)-pty
        if ddx*ddx+ddy*ddy>=64: return (ptx,pty)
        return SCAT[3]
    def target(s,g):
        if g.phase=='A':
            if g.t==0 and s.elroy>0 and g.mode=='S': return s.chase(g)
            return SCAT[g.t] if g.mode=='S' else s.chase(g)
        return (13,14)
    def noup(s,tx,ty): return (tx,ty) in ((12,14),(15,14),(12,26),(15,26))
    def choose(s,g,tx,ty):
        T=s.target(g); best=g.dir; sd=10**9
        upf = g.phase=='A' and s.noup(tx,ty)
        for d in (UP,LEFT,DOWN,RIGHT):
            if d==opp(g.dir): continue
            if d==UP and upf: continue
            nx,ny=tx+dx(d),ty+dy(d)
            if 0<=nx<28 and 0<=ny<36:
                t=GRID[ny][nx]
                if t!=WALL and (t!=DOOR or g.phase=='E'):
                    dist=(nx-T[0])**2+(ny-T[1])**2
                    if dist<sd: sd=dist; best=d
        return best
    def choose_fright(s,g,tx,ty):
        cw=(UP,RIGHT,DOWN,LEFT)
        start=s.rng.next04()
        for i in range(4):
            d=cw[(start+i)%4]
            if d==opp(g.dir): continue
            nx,ny=tx+dx(d),ty+dy(d)
            if nx<0 or nx>=28 or ny<0 or ny>=36:
                if ny==17 and d in (LEFT,RIGHT): return d
                continue
            if GRID[ny][nx] not in (WALL,DOOR): return d
        return g.dir
    def wrap(s,x):
        if x<=-16: return 28*8+8  # (MapWidth+1)*T = 232
        if x>=240: return -8
        return x
    def pixel(s,g):
        if g.phase=='H':
            g.Y+=g.bob
            if g.Y>=g.initY+4: g.Y=g.initY+4; g.bob=-1; g.dir=UP
            elif g.Y<=g.initY-4: g.Y=g.initY-4; g.bob=1; g.dir=DOWN
            return
        if g.phase=='X':
            tx_,ty_=14*8-4,14*8
            if g.X!=tx_:
                if g.X<tx_: g.X+=1; g.dir=RIGHT
                else: g.X-=1; g.dir=LEFT
            elif g.Y>ty_: g.Y-=1; g.dir=UP
            else:
                g.phase='A'; g.mode=s.mode; g.dir=RIGHT if g.rev else LEFT; g.rev=False
            return
        if aligned(g.X,g.Y):
            g.X=s.wrap(g.X)
            tx,ty=tile(g.X),tile(g.Y)
            if g.rev and g.phase=='A': g.dir=opp(g.dir); g.rev=False
            else:
                g.rev=False
                g.dir=s.choose_fright(g,tx,ty) if (g.phase=='A' and g.fr) else s.choose(g,tx,ty)
        g.X+=dx(g.dir); g.Y+=dy(g.dir)
    def step(s,eat=False,power=False):
        ev=[]
        if s.freeze>0:
            s.freeze-=1
            if s.freeze==0: s.eaten=None
            return ev
        s.waves_all()
        if s.frt>0:
            s.frt-=1
            if s.frt==0:
                for g in s.g: g.fr=False
        s.house_update()
        sp=s.sp
        dots=s.dots+(1 if eat else 0)
        for g in s.g:
            if g.t==0:
                if s.elroy_enabled:
                    s.elroy=2 if dots<=sp['e2d'] else 1 if dots<=sp['e1d'] else 0
                else: s.elroy=0
            tx,ty=tile(g.X),tile(g.Y)
            if g.phase=='E' and ty==14 and tx in (13,14):
                g.phase='X'; g.Y=136; g.X=108
                continue
            cs=sp['g']
            if g.t==0:
                if s.elroy==2: cs=sp['e2s']
                elif s.elroy==1: cs=sp['e1s']
            if g.phase=='H': cs=sp['g']*f32(0.5)
            elif g.phase=='X': cs=sp['g']*f32(0.4)
            elif g.phase=='E': cs=f32(2.0)
            else:
                if g.fr: cs=sp['gf']
                if ty==17 and (tx<=5 or tx>=22): cs=sp['t']
            g.acc=f32(g.acc+cs)
            n=int(g.acc); g.acc=f32(g.acc-n)
            for _ in range(n): s.pixel(g)
        if eat:
            ev.append('P' if power else 'D')
            s.on_dot()
            if power:
                s.ge=0
                if sp['fsecs']>0:
                    s.frt=sp['fsecs']*60
                    for g in s.g:
                        if g.phase=='E': continue
                        g.fr=True
                        if g.phase in 'AHX': g.rev=True
                else:
                    for g in s.g:
                        if g.phase in 'AHX': g.rev=True
        ptx,pty=tile(s.px),tile(s.py)
        for gi,g in enumerate(s.g):
            if tile(g.X)==ptx and tile(g.Y)==pty:
                if g.fr:
                    g.phase='E'; g.fr=False; s.ge+=1
                    s.points=min(200*2**(s.ge-1),1600); s.eaten=gi; s.freeze=60
                    ev.append('G%d'%s.points); break
                elif g.phase=='A':
                    ev.append('X'); break
        return ev
    elroy_enabled=True
