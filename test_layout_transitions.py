"""Exercise existing overlays across geometry changes, with UIKit calls recorded by layout_probe.py."""
from test_layout import *
from collections import Counter

def controls(views):
    return Counter((v['kind'],tuple(v['r'])) for k,v in views.items()
        if v['kind']!='view' or k in ['gridTitle','songCount','storeSource','search','timeline','resultStrip','tiles','importStatus','timeLabel','aKnob','bKnob','cursorKnob','aLabel','bLabel','card','timeActions'])

def check_resize(mode,states):
    p=Replay(*states[0])
    p.layout(mode)
    if mode=='Practice':p.iv('editing',1,'B')
    for size in states[1:]:
        w,h,left,bottom,top,right=size
        p.W=w;p.H=h;p.safe=(top,left,bottom,right)
        p.views[WIN]['rect']=[0,0,w,h]
        if mode=='Selection':p.run('showSelection')
        elif mode=='Results':p.run('updateResult')
        else:p.run('resizeOverlays')
        if mode=='Practice':
            p.run('updateTime')
            assert struct.unpack('<4d',p.c.mem_read(SELF+ivars['range'],32))==(20.,84.,55.,100.)
        if mode=='Custom':
            assert p.obj('customStart').get('interactive',1)
        a=controls(p.snapshot())
        q=Replay(*size);b=controls(q.layout(mode))
        assert a==b,(mode,size,'unexpected',a-b,'missing',b-a)
        for kind,(x,y,width,height) in a:
            assert min(x-left,y-top,w-right-x-width,h-bottom-y-height)>=-.001,(mode,size,x,y,width,height)
        if mode in ('Browse','Store','Export'):
            assert p.tile==q.tile
            if 'offset' in p.obj('tiles'):
                ratio=p.obj('tiles')['offset'][1]/(3412-p.obj('tiles')['rect'][3])
                assert 0<=ratio<=1
    return len(states)-1

def tools():
    n=0
    for w,h,i,b in [(568,320,0,0),(852,393,59,21)]:
        actions=['sort:','arm:','openCustom:','importZIP:','scanCharts:']
        for tag in range(1 if w==568 else 4,6):
            p=Replay(w,h,i,b);p.layout('More')
            item=next(k for k,v in p.views.items() if v.get('tag')==tag)
            p.events.clear();p.run('toolAction:',item)
            assert p.events[-1]==actions[tag-1] and not p.readiv('toolsShade')
            assert controls(p.snapshot())==controls(Replay(w,h,i,b).layout('Selection'))
            n+=1
    return n

def reopen_grid():
    # Fresh collection view, same controller. Before the fix the controller
    # would skip setItemSize on its second and subsequent visits to Browse.
    count=0
    for name,w,h,i,b in profiles:
        p=Replay(w,h,i,b)
        p.layout('Selection')
        seen=set()
        for visit in range(3):
            p.run('openBrowser:')
            view=p.readiv('tiles')
            assert view and view not in seen
            seen.add(view)
            for step,store in enumerate((0,1,0)):
                p.iv('inStore',store,'B')
                if step:p.run('libraryControls')
                tw,th=p.tile
                assert min(tw,th)>=104,(name,visit,store,p.tile)
                assert double(p.readiv('tileSize'))==tw and double(p.readiv('tileHeight'))==th
                if w==844:
                    assert (tw,th)==(158,125 if store else 135)
                    width=p.obj('tiles')['rect'][2]
                    assert int((width-32+10)//(tw+10))==4
                count+=1
            p.run('closeBrowser:')
            assert not p.readiv('tiles')
    return count

def browse_menus():
    def ivint(p,name):
        return struct.unpack('<i',p.c.mem_read(SELF+ivars[name],4))[0]
    count=0
    for name,w,h,i,b in profiles:
        if h>=500:continue
        for mode in ('Browse','Store','Export'):
            p=Replay(w,h,i,b)
            initial=p.layout(mode)
            for name2 in ('gridSort','gridFiles'):
                button=p.readiv(name2)
                p.run('openGridMenu:',button)
                if name2=='gridFiles' and mode!='Browse':
                    assert not p.readiv('gridMenu')
                    continue
                shown=p.snapshot()
                assert shown['closeGridMenu:']['r']==[0,0,w,h]
                actions={k:info['r'] for k,info in shown.items() if k not in initial
                    and k!='closeGridMenu:' and info['kind']=='button'}
                if name2=='gridFiles':
                    assert set(actions)=={'Import ZIP','Scan & Fix','Export'}
                else:
                    assert set(actions)=={'Default','Title ↕','Difficulty ↕','All songs',
                       'Available' if mode=='Store' else 'Ranked','Installed' if mode=='Store' else 'Unranked'}
                for k,(x,y,a,d) in actions.items():
                    assert min(a,d)>=44 and min(x-i,y,w-i-x-a,h-b-y-d)>=0,(name,k)
                assert all(not hit(x,y) for x,y in combinations(actions.values(),2))
                p.run('closeGridMenu:')
                assert p.snapshot()==initial and not p.readiv('gridMenu')
                count+=1
    for mode in ('Browse','Store','Export'):
        p=Replay(844,390,47,21)
        p.layout(mode)
        def dispatch(tag):
            p.run('openGridMenu:',p.readiv('gridSort' if tag<7 else 'gridFiles'))
            entry=next(k for k,v in reversed(list(p.views.items())) if v.get('tag')==tag)
            p.events.clear()
            p.run('gridMenuAction:',entry)
            assert not p.readiv('gridMenu')
            if tag<7:assert p.events==['rebuild']
        for tag,order in ((2,1),(2,-1),(3,2),(3,-2),(1,0)):
            dispatch(tag)
            assert ivint(p,'browseOrder')==order
            p.run('libraryControls')
        for tag in (5,6,4):
            dispatch(tag)
            assert ivint(p,'browseCategory')==tag-4
            p.run('libraryControls')
            assert ('clearFilter' in p.snapshot())==(tag!=4)
        if mode=='Browse':
            for tag,sel in enumerate(('importZIP:','scanCharts:','exportCharts:'),7):
                dispatch(tag)
                assert p.events==[sel]
        # Returning from the store must preserve an active This ZIP filter.
        p.iv('shownImports',0x202000)
        p.iv('browseCategory',2 if mode=='Store' else 3,'i')
        p.run('libraryControls')
        assert p.obj('gridTitle')['title']==('Installed ×' if mode=='Store' else 'This ZIP ×')
        filtered=p.snapshot()
        for k in ['gridTitle','songCount']:
            assert intersect(filtered['clearFilter']['r'],filtered[k]['r'])==filtered[k]['r']
        assert not hit(filtered['gridTitle']['r'],filtered['songCount']['r'])
        p.run('clearGridFilter:')
        assert not ivint(p,'browseCategory') and bool(p.readiv('shownImports'))==(mode=='Store')
        p.run('openGridMenu:',p.readiv('gridSort'))
        p.safe=(0,0,21,0)
        p.run('resizeOverlays')
        assert not p.readiv('gridMenu')
    return count

if __name__=='__main__':
    states=[(852,393,0,0,0,0),(852,393,59,21,0,59),(852,393,59,21,0,0),
            (852,393,0,21,0,59),(1194,834,0,20,0,0),(1024,768,0,0,0,0),
            (568,320,0,0,0,0),(693,320,40,21,0,40),(844,390,47,21,0,47),
            (1194,834,0,20,24,0),(852,393,59,21,0,59)]
    print('PASS',tools(),'More menu dispatches and returns to selection')
    print('PASS',reopen_grid(),'grid sizes on fresh collections, including repeated Browse and Store visits')
    print('PASS',browse_menus(),'Browse menu layouts and dismissals plus sort, filter, file actions and resize')
    n=sum(check_resize(mode,states) for mode in modes)
    n+=check_resize('More',states[:4]+states[6:9])
    print('PASS',n,'simulated geometry changes across',len(modes)+1,'views, including asymmetric insets and late safe area updates')
    for name,w,h,side,bottom in profiles:
        p=Replay(w,h,side,bottom);p.layout('Practice')
        for a,b,c in [(0,100,0),(0,100,100),(54.5,55,55),(99.5,100,0)]:
            p.c.mem_write(SELF+ivars['range'],struct.pack('<4d',a,b,c,100))
            p.run('updateTime');out=p.snapshot();track=out['timeline']['r']
            for index,key in enumerate(('aKnob','cursorKnob','bKnob')):
                x,y,tw,th=out[key]['r']
                assert min(intersect(track,out[key]['r'])[2:])>=27.99
                assert abs(y+th/2-track[1]-22-index*44)<.001
                assert abs(x+tw/2-track[0]-26-(track[2]-52)*(a,c,b)[index]/100)<.001
    print('PASS 84 A/B endpoint and playhead cases')
