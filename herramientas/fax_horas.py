# SPDX-License-Identifier: GPL-3.0-only
"""Horarios de WXFAX: del documento de la NOAA "Worldwide Marine Radiofacsimile Broadcast Schedules" a mods/wxfax/src/horas.h.
    pdftotext -layout rfax.pdf rfax.txt
    base/venv/Scripts/python herramientas/fax_horas.py rfax.txt
SEC: entre que lineas del texto esta cada emisora (edicion del 7-3-2025). Con otra edicion hay que mirarlas de nuevo."""
import re, sys
L = open(sys.argv[1], encoding="latin1").read().split("\n")
SEC=[('JMH',142,306),('HLL2',321,389),('CBV',540,605),('NOJ',624,734),('NMC',735,887),('NMG',888,972),('NMF',973,1071),('VMC',1092,1175),('KVM70',1186,1283),('SVJ4',1290,1313)]
ORD=['DWD','GYA','SVJ4','RBW','NMF','NMG','NMC','NOJ','KVM70','JMH','HLL2','VMC','CBV']
ACR=set('UTC GOES IR SW NE NW SE MB HR HPA MSLP VMC VMW NMF E W N S SST GMDSS I II SFC GTS LT JMH'.split())
def boni(t):
    t=re.sub(r'\s*\(\d\)$','',t).strip('() '); t=re.sub(r'(?i)(\d)\s?hpa',r'\1hPa',t)
    if sum(c.isupper() for c in t)>sum(c.islower() for c in t):
        w=[x if x[:1].isdigit() else x.upper() if x.strip('(),.').upper() in ACR else x.lower() for x in t.split(' ')]; t=' '.join(w); t=t[0].upper()+t[1:]
    t=re.sub(r'(\d)\s?hr\b',r'\1 h',t,flags=re.I); t=re.sub(r'(?i)(\d)\s?mb',r'\1 mb',t); t=t.replace('hPa',' hPa'); t=t[:50].strip(); return '' if t=='Manam' else t+')' if t.count('(')>t.count(')') else t
CAT=[(r'retransmission|rebroadcast',13),(r'schedule|symbols|manual|notice|request|information|test|broadcast sch',12),(r'satellite|goes|msat',14),(r'cyclone|tropical (storm|cycl)|typhoon|danger|hurricane',8),(r'\bice|iceberg',6),(r'wave|swell|sea state',2),(r'500|300|250|200',4),(r'850|700|velocity',5),(r'sea surface|water temp|current|sst|sea temp',7),(r'wind|streamline',3),(r'warning',10),(r'analysis|anal\b',0),(r'pressure|surface|prog|mslp|forecast',1)]
D=[];E=[]
for n,a,b in SEC:
    vis=set()
    for l in L[a-1:b]:
        m=re.match(r'\s*(\d{4}|-{4,6})(?:/(\d{4}|-{4,6}))?\s+(.+?)(?:\s{2,}|\s+1[2]0/5\d6|$)',l)
        if not m or m[3].startswith(('kHz','UTC','120/')): continue
        t=boni(m[3])
        if len(t)<4: continue
        c=next((k for p,k in CAT if re.search(p,t.lower())),15)
        h=re.search(r'(\d+)(?:/\d+)* ?h\b|H\+(\d+)',t); h=int(h[1] or h[2]) if h and c not in(12,13) else 0
        for q in (m[1],m[2]):
            if q and q.isdigit() and int(q)<2400 and int(q)%100<60 and q not in vis:
                vis.add(q)
                if t not in D: D.append(t)
                E.append((ORD.index(n),int(q),c,h if h<200 else 0,D.index(t)+1))
fh=open('mods/imagen/src/faxhoras.h').read(); v=[tuple(map(int,x)) for x in re.findall(r'\{ (\d+), (\d+), (\d+) \}',fh)]
for i,(q,c,h) in enumerate(v): E.append((0 if i<48 else 1,q,c,h,0))
E.sort()
assert not any('"' in t or '\\' in t for t in D) or 1
o='/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: que mapa manda cada emisora y a que hora UTC. Del documento de la NOAA del 7-3-2025\n * "Worldwide Marine Radiofacsimile Broadcast Schedules" (obra del gobierno de EE. UU., sin derechos). Lo hace herramientas/fax_horas.py. */\nstatic const char *const HT[] = { "",\n'
o+=''.join('    "%s",\n'%t.replace('"','').replace('\\','') for t in D)+'};\nstatic const struct { uint16_t hm; uint8_t e, c, h, t; } HO[] = {     /* e: emisora; c: que es; h: a cuantas horas; t: HT */\n'
for i in range(0,len(E),10): o+='    '+' '.join('{ %d, %d, %d, %d, %d },'%(q,e,c,h,t) for e,q,c,h,t in E[i:i+10])+'\n'
open('mods/wxfax/src/horas.h','w',encoding='ascii',errors='replace',newline='\n').write(o+'};\n'); print(len(D), "textos,", len(E), "mapas")
