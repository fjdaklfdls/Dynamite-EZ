"""Check the compiled layouts across landscape iPhone and iPad profiles."""
from layout_probe import *
from itertools import combinations
import UnityPy
# Name, UIKit landscape dimensions, symmetric side and bottom planning insets.
# Full-screen status bar hidden. These are test profiles, not observations of live safeAreaInsets.
profiles=[
 ('iPhone SE 1',568,320,0,0),('iPhone SE 2/3',667,375,0,0),('iPhone 8 Plus',736,414,0,0),
 ('iPhone X / 11 Pro',812,375,44,21),('iPhone 13 / 14',844,390,47,21),('iPhone 14 Pro / 15 / 16',852,393,59,21),
 ('iPhone 16 Pro',874,402,62,21),('iPhone XR / 11',896,414,44,21),('iPhone Air',912,420,68,20),
 ('iPhone 13 Pro Max',926,428,47,21),('iPhone 15 / 16 Plus',932,430,59,21),('iPhone 16 Pro Max',956,440,62,21),
 ('iPad mini 5 / 9.7″',1024,768,0,0),('iPad 10.2″',1080,810,0,0),('iPad Air 3',1112,834,0,0),
 ('iPad mini 6 / A17 Pro',1133,744,0,20),('iPad 10 / Air 11″',1180,820,0,20),('iPad Pro 11″',1194,834,0,20),
 ('iPad Pro 11″ M4',1210,834,0,20),('iPad Pro 12.9″',1366,1024,0,20),('iPad Pro 13″ M4',1376,1032,0,20)]
def native_config():
    with zipfile.ZipFile(ipa) as z:
        for lev,rectid in ((5,606),(2,340),(6,321)):
            env=UnityPy.load(z.read('Payload/dynamite.app/Data/level'+str(lev)))
            objects={o.path_id:o for o in env.objects}
            def match(f):
                t=objects[f].read()
                for c in objects[t.m_GameObject.path_id].read().m_Component:
                    o=objects[c.component.path_id]
                    if o.type.name=='MonoBehaviour' and len(o.get_raw_data())==76:
                        if struct.unpack_from('<iff2fi',o.get_raw_data(),32)==(1,100.,1.,960.,540.,1):return True
            assert match(rectid),('Unexpected canvas scaler',lev)
            if lev==5:
                s=objects[615].read().m_SizeDelta
                assert (s.x,s.y)==(960,540)
            if lev==2:
                # 960 x 540 center, 208 pt up. The bar's scale is 1/2.
                t=objects[341].read();p=objects[334].read()
                assert (t.m_AnchoredPosition.y,t.m_LocalScale.y,p.m_AnchoredPosition.y)==(208.,.5,4.)
def rect(x,y,w,h):return [round(u,3) for u in (x,y,w,h)]
def intersect(r,t):
    x,y,w,h=r;l,u,a,b=t
    return rect(max(x,l),max(y,u),max(0,min(x+w,l+a)-max(x,l)),max(0,min(y+h,u+b)-max(y,u)))
def hit(r,t):
    a=intersect(r,t)
    return a if min(a[2:])>.05 else None
def project(w,h):
    # Conservative visible footprints in the archived English iPad reference,
    # projected via the 960 x 540 centered, expanding Unity canvas.
    factor=min(w/960,h/540)
    def unity(l,t,r,b):return rect(w/2+(l-480)*factor,h/2+(t-270)*factor,(r-l)*factor,(b-t)*factor)
    def ref(size,l,t,r,b):
        s=960/size[0];top=(size[1]-size[0]*9/16)/2
        return unity(l*s,(t-top)*s,r*s,(b-top)*s)
    def old(*values):return ref((2388,1668),*values)
    def res(*values):return ref((840,587),*values)
    return {
        'Selection':{'Delete':old(1498,465,1883,545),'Options':old(1933,465,2318,545),
                 'Back':old(2103,215,2336,293),'Filter':old(188,354,1041,435),
                 'Selected song':old(510,755,1173,928),'Arrow':old(1327,767,1410,879),
                 'Status':old(1171,193,2069,283)},
        'Practice':{'Continue':unity(465.1,36.7,494.9,83.3)},
        'Results':{'Profile':res(32,66,162,114),'Counters':res(388,69,811,100),
                 'Song title':res(336,138,505,161),'Score':res(55,222,379,275),
                 'Back':res(716,430,837,467),'Retry':res(714,481,837,518)}}
def check(name,w,h,side,bottom):
    result={'name':name,'w':w,'h':h,'side':side,'bottom':bottom,'screens':{}}
    native=project(w,h)
    safe=[side,0,w-side*2,h-bottom]
    for mode in (*modes,'More'):
        if mode=='More' and 'moreButton' not in result['screens']['Selection']['views']:continue
        probe=Replay(w,h,side,bottom);frames=probe.layout(mode)
        r={k:j['r'] for k,j in frames.items()}
        controls=[k for k,j in frames.items() if j['kind']!='view' or k in ('search','timeline','resultStrip')]
        undersize=[];outside={};screen=[];collisions=[];predictions=[]
        for k in controls:
            x,y,a,b=r[k]
            if min(x,y,w-a-x,h-b-y)<-.01 or min(a,b)<1:screen.append(k)
            if k!='resultStrip' and min(a,b)<43.99:undersize.append(k)
            if min(x-side,y,w-side-x-a,h-bottom-y-b)<-.01:
                inside=intersect(safe,r[k])
                outside[k]=round(100*(1-inside[2]*inside[3]/(a*b)),2)
            for l,t in native.get(mode,{}).items():
                a=hit(r[k],t)
                if a:predictions.append([k,l,a])
        for k,l in combinations(controls,2):
            a=hit(r[k],r[l])
            if a:collisions.append([k,l,a])
        if mode=='Practice':
            assert all(min(intersect(r['timeline'],r[k])[2:])>10 for k in ['aKnob','bKnob','cursorKnob'])
            assert not any(hit(r[k],r[l]) for k,l in combinations(['card','timeLabel','timeline','timeActions'],2))
            assert not any(hit(r[k],native[mode]['Continue']) for k in ('card','timeLabel','timeline','timeActions'))
            assert r['timeline'][3]==132 and r['timeline'][2]>=220
            assert all(r[k][2]>=60 for k in ('rateSlider','flowSlider','judgeSlider'))
        if mode in ('Browse','Store','Export'):
            assert min(probe.tile)>=104
            assert r['tiles'][3]>=probe.tile[1]+14
            assert r['songCount'][2]>=100 and not hit(r['gridNavigation'],r['tiles'])
            assert all(r[k][2]>=(60 if k=='gridFiles' else 80) for k in controls if k not in ('gridBack','gridNavigation'))
            assert r['search'][2]>=124
            if h-bottom<500 or w-2*side<900:
                assert {'gridSort','gridBack','search'}<=set(controls)
                assert set(controls)-{'gridNavigation','gridSort','gridBack','search'}=={
                    'Browse':{'gridFiles','storeButton'},'Store':{'coverButton'},'Export':{'exportButton'}}[mode]
                assert not any(hit(r[k],r[l]) for k,l in combinations(controls+['songCount','gridTitle'],2))
                assert r['gridHeader'][3]==(80 if mode=='Store' else 60)
                if h-bottom>=350 or mode!='Store':
                    assert r['tiles'][3]>=14+2*probe.tile[1]+10
            else:
                assert {'levelOrder','defaultOrder','titleOrder','category'}<=set(controls)
                assert 'gridFiles' not in r and 'gridSort' not in r
        if mode=='More':
            assert 'toolsShade' in r and 'Close' in controls
            assert 'Import ZIP' in r and 'Scan & Fix' in r
        for k in ('card','timeLabel','timeActions','aLabel','bLabel','tiles','songCount','gridTitle','storeSource','importStatus'):
            if k in r:
                x,y,a,b=r[k];assert min(x-side,y,w-side-x-a,h-bottom-y-b)>=-.001,(name,k,r[k])
        assert not undersize and not outside and not predictions,(name,mode,undersize,outside,predictions)
        assert not screen and not collisions,(name,mode,screen,collisions)
        result['screens'][mode]=dict(views=r,controls=controls,small=undersize,out=outside,native=native.get(mode,{}),
                            overlaps=predictions,grid=probe.tile,offscreen=screen,intersections=collisions)
    return result
if __name__=='__main__':
    native_config()
    output=[check(*p) for p in profiles]
    print('IPA',fingerprint)
    print('PASS',len(output),'profiles',sum(len(p['screens']) for p in output),'view states')
    print('No EZ control outside the safe area, no collisions with projected controls, all touch targets at least 44pt.')
