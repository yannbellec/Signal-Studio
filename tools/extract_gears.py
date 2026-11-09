#!/usr/bin/env python3
"""
Build assets/data/gears.json from the Signal Studio app sources.

The gears of every card are declared in the app as C++ tables
(Source/Gears/<Card>GearGraph.cpp, or Generated/<Card>Gears.h for
cards migrated to contracts/gears/*.yaml). The gear types, their
nature, parameters and auto formulas are in Source/Gears/GearRegistry.cpp.
This script reads those tables as they are. Nothing is written by hand
except the display name and the family of each card (CARDS below).

    python3 tools/extract_gears.py <app checkout>/Source/Gears
"""
import re,json,glob,os,sys
D=sys.argv[1]
OUT=sys.argv[2] if len(sys.argv)>2 else os.path.join(os.path.dirname(__file__),'..','assets','data','gears.json')
def snake(n): return re.sub(r'(?<!^)(?=[A-Z])','_',n).lower()
def sc(t): return re.sub(r'//[^\n]*','',re.sub(r'/\*.*?\*/','',t,flags=re.S))
rd=lambda p: open(p,encoding='utf-8',errors='ignore').read()
reg=sc(rd(D+'/GearRegistry.cpp'))
params={}
for m in re.finditer(r'ParamDef\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};',reg,re.S):
    arr=[]
    for e in re.finditer(r'\{\s*"([^"]+)"\s*,\s*ParamType::(\w+)\s*,\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,\s*((?:"[^"]*"\s*)+)\s*,\s*([^,]+),\s*([^,]+),\s*(true|false)\s*\}',m.group(2),re.S):
        arr.append(dict(key=e.group(1),type=e.group(2),unit=e.group(3),default=e.group(4),auto=''.join(re.findall(r'"([^"]*)"',e.group(5)))))
    params[m.group(1)]=arr
ports={}
for m in re.finditer(r'PortDecl\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};',reg,re.S):
    ports[m.group(1)]=[dict(name=a,kind=b) for a,b in re.findall(r'\{\s*"([^"]+)"\s*,\s*PortKind::(\w+)\s*\}',m.group(2))]
gears={}
for m in re.finditer(r'\{\s*"(signalstudio\.gear\.[\w.]+)"\s*,\s*Nature::(\w+)\s*,\s*((?:"(?:[^"\\]|\\.)*"\s*)+),\s*(\w+)\s*,\s*(\d+)\s*(?:,\s*ChannelScope::(\w+))?\s*(?:,\s*(\w+)\s*,\s*(\d+))?\s*\}',reg,re.S):
    gears[m.group(1)]=dict(nature=m.group(2),summary=''.join(re.findall(r'"((?:[^"\\]|\\.)*)"',m.group(3))),params=params.get(m.group(4),[]),scope=m.group(6) or 'perChannel',ports=ports.get(m.group(7),[]) if m.group(7) else [])
lanes=sc(rd(D+'/Generated/GearLanes.h'))
settings={}
for c,i,o in re.findall(r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}',lanes.split('kSettings')[1].split('};')[0]):
    settings.setdefault(c,{})[i]=o
inserts={}
if 'kInsertOps' in lanes or 'Insert' in lanes:
    for blk in re.findall(r'\{\s*"(signalstudio\.[^"]+)"\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}',lanes):
        inserts[blk[0]]=dict(id=blk[1],label=blk[2],after=blk[3])
cards={}
for f in sorted(glob.glob(D+'/*GearGraph.cpp')):
    base=os.path.basename(f)[:-len('GearGraph.cpp')]
    t=sc(rd(f)); h=f[:-4]+'.h'; hraw=rd(h) if os.path.exists(h) else ''
    gen=None
    mg=re.search(r'#include\s+"Gears/Generated/(\w+)\.h"',t+hraw)
    if mg and mg.group(1)!='GearLanes': gen=sc(rd(D+'/Generated/'+mg.group(1)+'.h'))
    src=gen or t
    consts=dict(re.findall(r'constexpr\s+const\s+char\s*\*\s*(\w+)\s*=\s*"([^"]*)"',sc(hraw)+t))
    cv=lambda s: consts.get(s.strip(),s.strip().strip('"'))
    inst=[];wires=[]
    m=re.search(r'InstanceDecl\s+\w+\[\]\s*=\s*\{(.*?)\n\};',src,re.S)
    if m:
        for a,b,c in re.findall(r'\{\s*([\w"\.]+)\s*,\s*([\w"\.:]+)\s*,\s*([\w"\.]*)\s*\}',m.group(1)):
            inst.append(dict(id=cv(a),gear=cv(b),role=cv(c) if c else ''))
    m=re.search(r'WireDecl\s+\w+\[\]\s*=\s*\{(.*?)\n\};',src,re.S)
    if m:
        for a,b,c,d in re.findall(r'\{\s*([\w"\.]+)\s*,\s*([\w"\.]+)\s*,\s*([\w"\.]+)\s*,\s*([\w"\.]+)\s*\}',m.group(1)):
            wires.append({'from':cv(a),'fromPort':cv(b),'to':cv(c),'toPort':cv(d)})
    layout={}
    if gen:
        for i,l,x,y in re.findall(r'\{\s*"(\w+)"\s*,\s*"(\w+)"\s*,\s*([\d.]+)\s*,\s*([\d.]+)\s*\}',gen): layout[i]=dict(lane=l,x=float(x),y=float(y))
    ids=re.findall(r'"(signalstudio\.(?!gear)[a-z_0-9]+)"',t+hraw+(gen or ''))
    cid=ids[0] if ids else 'signalstudio.'+snake(base)
    hd=re.search(r'/\*\*(.*?)\*/',hraw,re.S)
    cards[snake(base)]=dict(card=cid,doc=re.sub(r'\s*\*\s*',' ',hd.group(1)).strip() if hd else '',instances=inst,wires=wires,layout=layout)
for k,v in cards.items():
    s=settings.get(v['card'],{}); 
    for i in v['instances']:
        n=gears.get(i['gear'],{}).get('nature','?')
        i['lane']=v['layout'].get(i['id'],{}).get('lane') or ('setting' if i['id'] in s else {'signal':'signal','construction':'construction','calculate':'setting'}.get(n,'setting'))
        if i['id'] in s: i['feeds']=s[i['id']]
    if v['card'] in inserts: v['insertOp']=inserts[v['card']]

ALIAS={'signalstudio.auto_reject':'signalstudio.autoreject','signalstudio.baseline':'signalstudio.baseline_correction'}
F=['Filters','Reference and channels','Epochs and cleaning','Spectral and time-frequency','CCEP','Connectivity','Statistics and models']
CARDS={
 'band_pass':('Band Pass',0),'high_pass':('High Pass',0),'low_pass':('Low Pass',0),'notch':('Notch',0),'detrend':('Detrend',0),'resample':('Resample',0),
 'car':('Common Average Reference',1),'bipolar':('Bipolar',1),'reref':('Re-reference',1),'linked_mastoids':('Linked Mastoids',1),'drop_channels':('Drop Channels',1),'manual_interpolation':('Manual Interpolation',1),'region_labels':('Region Labels',1),
 'crop':('Crop',2),'epoching':('Epoching',2),'baseline':('Baseline Correction',2),'reject_variance':('Reject Variance',2),'auto_reject':('AutoReject',2),'mne_threshold':('MNE Threshold Reject',2),'ica':('ICA',2),'crowther':('Crowther Artefact Blank',2),'averaging':('Averaging',2),'average_by_site':('Average by Site',2),'epochs_overlay':('Epochs Overlay',2),
 'band_power':('Band Power',3),'psd_welch':('PSD Welch',3),'psd_multitaper':('PSD Multitaper',3),'morse_tfr':('Morse TFR',3),'morse_induced_total':('Morse Induced / Total',3),'tf_significance':('TF Significance',3),'tfz_fractions':('TFZ Fractions',3),
 'ccep_peaks':('CCEP Peaks',4),'ccep_response_metrics':('CCEP Response Metrics',4),'ccsr_group_average':('CCSR Group Average',4),'excitability':('Excitability',4),'waveform_correlation':('Waveform Correlation',4),'virtual_stim':('Virtual Stimulation',4),
 'functional_connectivity':('Functional Connectivity',5),'region_connectivity':('Region Connectivity',5),'graph_centrality':('Graph Centrality',5),
 'lmm':('Linear Mixed Model',6),'ltv_model':('LTV Model',6),'logistic_ez':('Logistic EZ',6),'svm':('SVM',6),'soz_validation':('SOZ Validation',6),'clinical_correlation':('Clinical Correlation',6),'cohort_collector':('Cohort Collector',6),
}
missing=set(cards)-set(CARDS)
if missing: sys.exit('no display name for: '+', '.join(sorted(missing)))
out=[]
for key,(name,fam) in sorted(CARDS.items(),key=lambda kv:(kv[1][1],list(CARDS).index(kv[0]))):
    v=cards[key]; cid=ALIAS.get(v['card'],v['card'])
    s=settings.get(cid,{}); ins=inserts.get(cid)
    inst=[]
    for i in v['instances']:
        n=gears[i['gear']]['nature']
        lane=v['layout'].get(i['id'],{}).get('lane') or ('setting' if i['id'] in s else {'signal':'signal','construction':'construction'}.get(n,'setting'))
        inst.append({'id':i['id'],'gear':i['gear'],'role':i['role'],'lane':lane})
    wires=[{'from':w['from'],'fromPort':w['fromPort'],'to':w['to'],'toPort':w['toPort']} for w in v['wires']]
    # Same drawing rule as GearsMontageBridge::applyLanes in the app.
    sig=lambda port: port.startswith('channels_') or port.startswith('signal_')
    if ins and not any(x['id']==ins['id'] for x in inst) and any(x['id']==ins['after'] for x in inst):
        wi=-1
        for k,w in enumerate(wires):
            if w['from']==ins['after'] and sig(w['fromPort']) and sig(w['toPort']): wi=k
        if wi>=0:
            old=wires.pop(wi)
            inst.append({'id':ins['id'],'gear':'signalstudio.gear.library_call','role':ins['label'],'lane':'signal'})
            wires.append({'from':ins['after'],'fromPort':old['fromPort'],'to':ins['id'],'toPort':'signal_in'})
            wires.append({'from':ins['id'],'fromPort':'signal_out','to':old['to'],'toPort':old['toPort']})
    for iid,op in s.items():
        if not any(x['id']==iid for x in inst) or not any(x['id']==op for x in inst): continue
        ii=[w for w in wires if sig(w['fromPort']) and sig(w['toPort']) and w['to']==iid]
        oo=[w for w in wires if sig(w['fromPort']) and sig(w['toPort']) and w['from']==iid]
        wires=[w for w in wires if w not in ii and w not in oo]
        for x in ii:
            for y in oo:
                if x['from']!=y['to']: wires.append({'from':x['from'],'fromPort':x['fromPort'],'to':y['to'],'toPort':y['toPort']})
        wires.append({'from':iid,'fromPort':'value_out','to':op,'toPort':'args'})
    if ins and s:
        outId=next((x['id'] for x in inst if x['id']=='out' or x['id'].endswith('_out')),'')
        hasOut=any(w['from']==ins['id'] and sig(w['fromPort']) for w in wires)
        outFed=any(w['to']==outId and sig(w['toPort']) for w in wires)
        if outId and not hasOut and not outFed:
            wires.append({'from':ins['id'],'fromPort':'signal_out','to':outId,'toPort':'channels_in'})
    out.append({'key':key,'id':cid,'name':name,'family':F[fam],'instances':inst,'wires':wires})
used={i['gear'] for c in out for i in c['instances']}
G={k:{'nature':g['nature'],'summary':g['summary'],'scope':g['scope'],'params':g['params']} for k,g in gears.items() if k in used}
if 'signalstudio.gear.library_call' not in G:
    G['signalstudio.gear.library_call']={'nature':'signal','summary':'The library call this card reproduces','scope':'allChannels','params':[]}
json.dump({'source':'Signal Studio app, Source/Gears','families':F,'gearTypes':len(gears),'cards':out,'gears':G},open(OUT,'w'),separators=(',',':'))
print(len(out),'cards',sum(len(c['instances']) for c in out),'gear instances',len(G),'gear types used of',len(gears))
