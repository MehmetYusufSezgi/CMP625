"""Milestone 4. Read only the approved Milestone 3 batch. No simulator calls."""
import csv
import json
import math
from pathlib import Path
from statistics import mean, median, stdev

import matplotlib as mpl
mpl.use('Agg')
from matplotlib import pyplot as plt
from matplotlib.lines import Line2D
import numpy as np
from scipy.stats import t, sem

root = Path(__file__).resolve().parents[1]
batch = root/'results/batch-20261227-094247-2c06rb0g'
verified = batch/'verification-m2hwcq5j'
inputs = batch/'analysis-inputs'
out = root/'results/milestone4'
out.mkdir(exist_ok=True)
conditions = ['C1','C2','C3','C4']
blocks = range(201,211)
metrics = ['pdr_pct','delay_ms','control','payload_bytes','sends_per_delivery','bytes_per_delivery']


def rows(path):
    with path.open() as f:
        return list(csv.DictReader(f))


def save(name, records):
    with (out/name).open('w') as f:
        w = csv.DictWriter(f, fieldnames=records[0], lineterminator='\n')
        w.writeheader()
        w.writerows(records)


def check(test, message):
    if not test:
        raise ValueError(message)


def describe(x):
    return dict(n=len(x), mean=mean(x), sd=stdev(x), median=median(x), minimum=min(x), maximum=max(x))


attempts = rows(batch/'attempts.csv')
individual = rows(verified/'individual.csv')
differences = rows(verified/'differences.csv')
check((len(attempts),len(individual),len(differences)) == (40,80,40), 'Batch size')
arms = {(r['condition'],int(r['run']),int(r['weight'])):r for r in individual}
delta = {(r['condition'],int(r['run'])):r for r in differences}
check(len(arms)==80 and len(delta)==40, 'Repeated identifiers')
for a in attempts:
    key = a['condition'],int(a['run'])
    check(a['status']=='0' and delta[key]['directory']==a['directory'], 'Unvalidated pair')
    data = json.loads((inputs/Path(a['directory']).name/'metrics.json').read_text())
    for w, label in [(0,'baseline'),(8,'enhanced')]:
        r = arms[(*key,w)]
        m = data[label]
        check(r['directory']==a['directory'] and m['rx']>0 and not m['duplicates'], 'Pair identity/delivery')
        values = dict(m, sends_per_delivery=m['control']/m['rx'], bytes_per_delivery=m['payload_bytes']/m['rx'])
        for field in metrics+['tx','rx']:
            check(math.isclose(float(r[field]), values[field]), field)

descriptive, paired, series = [], [], {}
for metric in metrics:
    for c in conditions:
        b,e = [[float(arms[c,i,w][metric]) for i in blocks] for w in (0,8)]
        d = [y-x for x,y in zip(b,e)]
        check(all(math.isclose(v,float(delta[c,i][metric]),abs_tol=1e-10) for i,v in zip(blocks,d)), metric)
        for name,x in [('weight_0',b),('weight_8',e),('paired_difference',d)]:
            descriptive.append(dict(condition=c,metric=metric,series=name,**describe(x)))
        half = t.ppf(.975,len(d)-1)*stdev(d)/math.sqrt(len(d))
        ci = mean(d)-half,mean(d)+half
        check(np.allclose(ci,t.interval(.95,9,loc=np.mean(d),scale=sem(d))), 'CI cross-check')
        paired.append(dict(condition=c,metric=metric,**describe(d),lower95=ci[0],upper95=ci[1],
                           negative=sum(x<0 for x in d),zero=d.count(0),positive=sum(x>0 for x in d)))
        series[metric,c] = b,e,d,ci
        print(c,metric,*(round(x,5) for x in [mean(b),mean(e),mean(d),median(d),*ci]))
save('descriptive.csv',descriptive)
save('paired.csv',paired)

# Reconstruct each C4 flow from source attempts and first matching sink arrivals.
flows = []
for i in blocks:
    folder = inputs/Path(delta['C4',i]['directory']).name
    events = []
    for arm,w in [('baseline',0),('enhanced',8)]:
        sent,received = set(),set()
        for p in rows(folder/arm/'application.csv'):
            k = int(p['source']),p['app'],p['seq']
            if p['sink']=='-1':
                sent.add(k)
            else:
                check(int(p['sink'])==49-k[0] and k in sent,'Sink')
                received.add(k)
        check(len(sent)==int(arms['C4',i,w]['tx']) and len(received)==int(arms['C4',i,w]['rx']), 'C4 counts')
        events.append((sent,received))
    check(events[0][0]==events[1][0], 'C4 offered packets')
    for src in range(49,44,-1):
        tx,b,e = [sum(k[0]==src for k in group) for group in (events[0][0],events[0][1],events[1][1])]
        flows.append(dict(run=i,source=src,sink=49-src,tx=tx,baseline_rx=b,enhanced_rx=e,delta_rx=e-b))
save('c4-flows.csv',flows)

# Physical sizes in inches. PDFs retain vector marks and embedded fonts.
mpl.rcParams.update({'font.size':9,'font.family':'DejaVu Sans','pdf.fonttype':42,
                     'axes.spines.top':False,'axes.spines.right':False,'axes.spines.left':False,
                     'axes.edgecolor':'#b7c3cc','axes.labelcolor':'#21374a','text.color':'#152c40',
                     'xtick.color':'#354e60','ytick.color':'#354e60','xtick.major.size':0,
                     'ytick.major.size':0,'axes.axisbelow':True})
blue,orange,ink = '#00689D','#C74C09','#152c40'
labels = ['C1','C2','C3','C4']
units = ['PDR (%)','Mean delay (ms)','Control transmissions','Control payload (bytes)',
         'Control sends / delivery','Control bytes / delivery']
titles = ['Delivery ratio','Delivered-packet delay','Control transmissions','Control payload',
          'Transmissions per delivery','Payload bytes per delivery']


def publish(fig, name):
    fig.savefig(out/(name+'.pdf'),metadata={'CreationDate':None,'ModDate':None})
    fig.savefig(out/(name+'.png'),dpi=400)
    plt.close(fig)


def plot(name, indices):
    h = 1.33+2.72*len(indices)
    fig,axes = plt.subplots(len(indices),2,figsize=(8.5,h),squeeze=False)
    fig.subplots_adjust(left=.09,right=.97,top=1-.74/h,bottom=.61/h,wspace=.29,hspace=.59)
    legend = [Line2D([],[],marker=mark,color=color,linestyle='none',markersize=5,label=label)
              for mark,color,label in [('o',blue,'Weight 0'),('^',orange,'Weight 8'),('o','#93a5b4','Run difference'),
                                       ('D',ink,'Mean difference and 95% CI')]]
    fig.legend(handles=legend,loc='upper center',bbox_to_anchor=(.52,1-.015/h),ncol=4,frameon=False,fontsize=8.5)
    for j,index in enumerate(indices):
        left,right = axes[j]
        metric = metrics[index]
        left.set_title(titles[index],loc='left',fontweight='bold',fontsize=10)
        right.set_title('Weight 8 − weight 0'+(' (percentage points)' if index==0 else ''),loc='left',fontweight='bold',fontsize=10)
        left.grid(axis='y',color='#e2e8ed')
        right.grid(axis='x',color='#e2e8ed')
        right.axvline(0,ls='--',lw=1,color='#53697a')
        for k,c in enumerate(conditions):
            b,e,d,ci=series[metric,c]
            for x,y in zip(b,e):
                left.plot([k-.16,k+.16],[x,y],lw=.8,color='#9fb1bd',alpha=.8)
            left.scatter([k-.16]*10,b,color=blue,s=17,zorder=3,edgecolor='white',linewidth=.35)
            left.scatter([k+.16]*10,e,color=orange,s=22,marker='^',zorder=3,edgecolor='white',linewidth=.35)
            right.scatter(d,k+np.linspace(-.24,.24,10),s=14,color='#93a5b4',linewidth=0,zorder=2)
            right.errorbar(mean(d),k,xerr=ci[1]-mean(d),fmt='D',color=ink,ms=5,capsize=3,lw=1.6,zorder=4)
        left.set(xticks=range(4),xticklabels=labels,xlim=(-.53,3.53),ylabel=units[index])
        right.set(yticks=range(4),yticklabels=labels,ylim=(3.5,-.5))
        right.margins(x=.09)
        right.xaxis.set_major_locator(mpl.ticker.MaxNLocator(nbins=5))
        if index==0:
            left.set_ylim(top=102)
        for ax in (left,right):
            ax.tick_params(labelsize=8.5)
    fig.text(.09,.105/h,'C1   5–10 m/s · 2,048 bps      C2   5–10 · 8,192      C3   15–25 · 2,048      C4   15–25 · 8,192',fontsize=8.5)
    publish(fig,name)


plot('pdr',[0])
plot('delay',[1])
plot('control-raw',[2,3])
plot('control-normalized',[4,5])

fig,(left,right)=plt.subplots(1,2,figsize=(8.5,4.15),gridspec_kw={'width_ratios':[1,1.35]})
fig.subplots_adjust(left=.096,right=.98,bottom=.16,top=.85,wspace=.19)
losses = np.array([r['delta_rx'] for r in flows]).reshape(10,5)
check(all(sum(row)==int(delta['C4',i]['rx']) for i,row in zip(blocks,losses)), 'Flow deltas')
net=losses.sum(axis=1)
left.barh(range(10),net,color=[orange if v<0 else blue for v in net],height=.56)
left.axvline(0,color=ink,lw=.8)
left.set(yticks=range(10),yticklabels=list(blocks),ylabel='Random-run block',ylim=(9.5,-.5),
         xlim=(-680,175),xlabel='Change in delivered packets')
left.grid(axis='x',color='#e2e8ed')
for k,v in enumerate(net):
    left.text(v+(-12 if v<0 else 12),k,f'{v:+d}' if v else '0',ha='right' if v<0 else 'left',va='center',fontsize=8)
right.imshow(losses,aspect='auto',cmap=mpl.colors.LinearSegmentedColormap.from_list('flow',[orange,'#f6f8fa',blue]),vmin=-410,vmax=410)
right.set(xticks=range(5),xticklabels=[f'{49-i} → {i}' for i in range(5)],yticks=[],xlabel='Source → sink')
for (i,j),v in np.ndenumerate(losses):
    right.text(j,i,f'{v:+d}' if v else '0',ha='center',va='center',color='white' if abs(v)>250 else ink,fontsize=8.5)
left.set_title('C4   All five flows',loc='left',fontsize=11,fontweight='bold')
right.set_title('C4   By flow, 479 packets offered per flow',loc='left',fontsize=10,fontweight='bold')
fig.text(.096,.015,'Weight 8 − weight 0. Negative values indicate fewer deliveries with the trend penalty enabled.',fontsize=8)
publish(fig,'c4')
