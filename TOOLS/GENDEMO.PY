# Genere SRC/DEMODATA.H a partir de asset/demo.txt du projet .NET
import sys
d={'Right':0,'Left':1,'Up':2,'Down':3}; ents=[]
for l in open(sys.argv[1],encoding='utf-8-sig'):
    l=l.strip()
    if l and l[0]!='#':
        f,k=l.split(); ents.append((int(f),d[k]))
print("struct DemoEntry { u16 frame; u8 dir; };\nstatic const DemoEntry demo_entries[] = {")
print(",".join(" {%d,%d}"%e for e in ents)); print("};\n#define DEMO_COUNT (sizeof(demo_entries) / sizeof(demo_entries[0]))")
