import math
def stars(cx,cy,r,n,rot=0,fill='#f5c842',rr=None):
    out=[]
    for i in range(n):
        a=rot+2*math.pi*i/n
        out.append(f'<circle cx="{cx+r*math.cos(a):.1f}" cy="{cy+r*math.sin(a):.1f}" r="{rr or 4}" fill="{fill}"/>')
    return ''.join(out)
F={}
F['EMU']='''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 480"><rect width="640" height="480" fill="#12306b"/><rect y="200" width="640" height="80" fill="#1d4a9c"/>
<g fill="#f5c842"><path d="M320 120l36 60-36 60-36-60z"/><path d="M200 210l22 36-22 36-22-36z"/><path d="M440 210l22 36-22 36-22-36z"/><path d="M320 300l22 36-22 36-22-36z" transform="translate(0,-12)"/></g></svg>'''
F['AIA']='''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 480"><rect width="640" height="480" fill="#0b6b57"/>
<g fill="none" stroke="#f2f7f3" stroke-width="22" stroke-linecap="round"><path d="M40 330q70-48 140 0t140 0 140 0 140 0"/><path d="M40 410q70-48 140 0t140 0 140 0 140 0"/></g>
<circle cx="320" cy="170" r="70" fill="#f5c842"/><path d="M320 112l17 40 44 3-34 28 11 42-38-24-38 24 11-42-34-28 44-3z" fill="#0b6b57"/></svg>'''
F['CBF']='''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 480"><rect width="640" height="480" fill="#0fa3b1"/><rect y="150" width="640" height="180" fill="#f7e8a4"/><rect y="150" width="640" height="26" fill="#e07a1f"/><rect y="304" width="640" height="26" fill="#e07a1f"/>
<circle cx="320" cy="240" r="62" fill="#e8402a"/>'''+stars(320,240,98,7,-math.pi/2,'#12306b',9)+'''</svg>'''
F['PIC']='''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 480"><rect width="640" height="480" fill="#0b3d91"/><path d="M0 340q80-56 160 0t160 0 160 0 160 0v140H0z" fill="#d9322b"/><path d="M0 300q80-56 160 0t160 0 160 0 160 0" fill="none" stroke="#fff" stroke-width="16"/>'''+stars(320,170,92,8,-math.pi/2,'#fff',14)+'''</svg>'''
F['AET']='''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 480"><rect width="640" height="480" fill="#1b1f4b"/><path d="M0 480L640 0v140L190 480z" fill="#5b3fd0"/><path d="M0 330L460 0h120L0 420z" fill="#2c2a7a" opacity=".6"/>
<circle cx="320" cy="240" r="96" fill="none" stroke="#e8ecff" stroke-width="14"/><path d="M320 150l24 76 76 14-76 24-24 76-24-76-76-24 76-14z" fill="#e8ecff"/></svg>'''
for k,v in F.items(): open(f'/tmp/cc/gen/{k.lower()}.svg','w').write(v)
print(list(F))
