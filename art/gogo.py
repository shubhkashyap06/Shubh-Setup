# Gogo, drawn as text. Each letter is one pixel. Layers are stacked into frames.
# python3 art/gogo.py        draws every frame into sheet.png
# python3 art/gogo.py .      writes src/gogo_art.h, src/gogo.ico and docs/gogo.js
W, H = 36, 34
PAL = {  # R, r and y are the scarf: they follow the wallpaper in the app
 '#':'3a2220','o':'e2a25a','h':'f4c283','d':'c5843f','e':'7d4a2b','E':'5f3520','i':'d98f7d',
 'c':'fff3df','s':'ead3b4','n':'2b1a1f','k':'22151b','w':'ffffff','p':'f58a9b','P':'d9606f','b':'f7a58c',
 't':'8fd8ff','T':'4aa8ee','R':'e2453c','r':'b22f35','y':'ffd257',
 'g':'aab4c8','G':'6c7690','u':'dfe6f2','B':'3f7fd6','C':'9adcff','m':'9a5a34','M':'d59a63','v':'f4f6ff','x':'f0566a','f':'aab4c8'}
HEAD = '''
.....##########.....
...##hhhhcchhhh##...
..#hhooooccoooohh#..
.#hooooooccoooooho#.
.#oooooooccoooooooo#
#ooooooooccoooooooo#
#ooooooooccoooooooo#
#ooooooooccoooooooo#
#oooooooccccooooooo#
#obboooccnnccooobbo#
#obboocccnncccoobbo#
.#oooccccccccccooo#.
.#ooocccccccccccoo#.
.#dooccccccccccood#.
..##dsccccccccsd##..
....############....
'''
EAR_UP = '''
...##...
..#ee#..
.#eiie#.
.#eiiee#
#eeiieee
#eeeieee
.#eeeee.
'''
EAR_FOLD = '''
..######.
.#eeeeee#
#eeeeeEe#
eeeeeEEe#
eeeeEeee#
.eee#ee#.
....###..
'''
EAR_DOWN = '''
...####
..#eeee
.#eeeee
#eeeeEe
#eeeeE.
#eeeE#.
#eeee#.
.#ee#..
..##...
'''
EYE = '''
.kk.
kwkk
kkkk
.kk.
'''
EYE_HAPPY = '''
.kk.
k..k
'''
EYE_SHUT = '''
k..k
.kk.
'''
EYE_WET = '''
.kkk.
kwkkk
kkkwk
ktttk
.kkk.
'''
BROW = '''
...kk
.kk..
'''
M_NEUTRAL = '''
.k.kk.k.
..k..k..
'''
M_SMILE = '''
k..kk..k
.kkkkkk.
.kPppPk.
.kppppk.
..kppk..
...kk...
'''
M_SAD = '''
...kk...
..k..k..
.k....k.
'''
SIT = '''
.....##############.....
....#RRRRRRRRRRRRRR#....
....#rRRRRRyyRRRRRr#....
...#oorrRRRyyRRRrroo#...
...#oooorRRRRRRroooo#...
..#ooocccrRRRRrcccooo#..
..#oooccccrRRrccccooo#..
.#oooocccccrrcccccoooo#.
.#oooccccccccccccccooo#.
#ddoo#cccc#cc#cccc#oodd#
#dooo#cccc####cccc#oood#
#dooo#cccc#..#cccc#oood#
.#dd#ccscs#..#scscc#dd#.
..#########..#########..
'''
TAIL_A = '''
...###..
..#ccc#.
.#cooo#.
.#oo##..
#ooo#...
#ooo#...
.#ooo#..
..#ooo#.
...###..
'''
WALK = '''
.....####################...
...##hhhhhhhhhhhhhhhhhhhh##.
..#oooooooooooooooooooooooo#
.#ooooooooooooooooooooooooo#
.#ooooooooooooooooooooooooo#
.#dooooooooooooooooooooooco#
.#ddooooccccccccccccooooccc#
..#ddocccccccccccccccooccc#.
...#######################..
'''
LEG = '''
#ooo#
#ooo#
#ooo#
#ccc#
#ccc#
.###.
'''
TAIL_WALK = ['''
..###...
.#ccc#..
#cooo#..
#oo##...
#oo#....
.#oo##..
..#ooo#.
...#ooo#
''','''
.###....
#ccc#...
#cooo#..
.##oo#..
..#oo#..
..#oo##.
..#oooo#
...#oooo
''']
CURL = '''
..........##########............
.......###hhhhhhhhhh###.........
.....##hhooooooooooooooo##......
....#hooooooooooooooooooooo#....
...#ooooooooooooooooooooooooo#..
..#oooooooooooooooooooooooooo#..
..#ooooooooooooooooooooooooooo#.
.#oooooooooooooooooooooooooooo#.
.#oooooooooooooooooooooooooooo#.
.#dooooooooooooooooooooooooooo#.
#ccc##ooooooooooooooooooooooodd#
#ccooo####ooooooooooooooooooodd#
.#ooooooo#cccccccccccccccccccd#.
..############################..
'''
BOWL = '''
..##############..
.#CCCwCCCCCCCCCC#.
#################.
#BBBBBBBBBBBBBBBB#
.#BBvvBBvBBvvBBB#.
.#BBBBBBBBBBBBBB#.
..##############..
'''
CUP = '''
.#########...
#mMMMmmmmm#..
#uuuuuuuuu###
#vvvvvvvvv#.#
#vvxvxvvvv#.#
#vvxxxvvvv##.
#vvvxvvvvv#..
.#vvvvvvv#...
..#######....
'''
STEAM = ['''
..f...f.
.f...f..
..f...f.
.f...f..
f...f...
''','''
.f...f..
f...f...
.f...f..
..f...f.
.f...f..
''']
BELL = '''
.##......##.
#yy#.##.#yy#
#y##vvvv##y#
.##vvvkvvv#.
.#vvvvkvvvv#
.#vvvvkkkvv#
.#vvvvvvvvv#
..#vvvvvvv#.
..#########.
..##.....##.
'''
WEIGHT = '''
.###..............###.
#GgG#............#GgG#
#GgG##############GgG#
#GgGuuuuuuuuuuuuuuGgG#
#GgG##############GgG#
#GgG#............#GgG#
.###..............###.
'''
HEART = '''
.x.x.
xxxxx
xxxxx
.xxx.
..x..
'''
ZED = '''
vvvv
..v.
.v..
vvvv
'''
def grid(t): return t.strip('\n').split('\n')
def blank(): return [['.']*W for _ in range(H)]
def put(c, t, x, y, flip=False, dark=False):
    for j,row in enumerate(grid(t)):
        if flip: row=row[::-1]
        for i,ch in enumerate(row):
            if dark: ch={'o':'d','c':'s','h':'d'}.get(ch,ch)
            if ch!='.' and 0<=x+i<W and 0<=y+j<H: c[y+j][x+i]=ch
    return c
def dots(c, pts, ch):
    for x,y in pts:
        if 0<=x<W and 0<=y<H: c[y][x]=ch
def head(c, x, y, ears='up', eyes='open', mouth='neutral'):
    if ears=='up':   put(c,EAR_UP,x+1,y-5); put(c,EAR_FOLD,x+11,y-4)
    put(c,HEAD,x,y)
    if ears=='up':   put(c,'\n'.join(grid(EAR_UP)[5:]),x+1,y); put(c,'\n'.join(grid(EAR_FOLD)[3:]),x+11,y-1)
    if ears=='down': put(c,EAR_DOWN,x-3,y+1); put(c,EAR_DOWN,x+16,y+1,True)
    e={'open':EYE,'happy':EYE_HAPPY,'shut':EYE_SHUT,'cry':EYE_WET,'sob':EYE_SHUT,'none':'.'}[eyes]; dy={'open':5,'happy':6,'shut':7,'cry':5,'sob':7,'none':0}[eyes]
    a=3; b=x+20-a-len(grid(e)[0])
    put(c,e,x+a,y+dy); put(c,e,b,y+dy,eyes=='cry')
    if eyes in ('cry','sob'): put(c,BROW,x+3,y+2+(eyes=='sob')); put(c,BROW,x+12,y+2+(eyes=='sob'),True)
    m,my={'neutral':(M_NEUTRAL,11),'smile':(M_SMILE,11),'sad':(M_SAD,11),'none':('.',0)}[mouth]
    put(c,m,x+6,y+my); return c
def sit(ears='up',eyes='open',mouth='neutral',tail=0,bob=0):
    c=blank(); put(c,TAIL_A,26+tail,21-tail); put(c,SIT,5,20); return head(c,7,5+bob,ears,eyes,mouth)
def cry(n, sob=False):
    c=sit('down','sob' if sob else 'cry','sad',0,1); x,y=7,6
    for a,m in ((x+3,0),(x+15,1)):              # a stream down each cheek
        for j in range(9 if sob else 10,16): dots(c,[(a+m,y+j)],'w' if (j+n)%3==0 else 't'); dots(c,[(a+1-m,y+j)],'T' if (j+n)%3 else 't')
    for k in range(2):                          # drops flying off, one after the other
        q=(n+k*2)%4
        for a in (x-4-q,x+22+q): dots(c,[(a,y+9+q*3)],'t'); dots(c,[(a,y+10+q*3)],'T')
    dots(c,[(a,33) for a in ((3,4,31,32) if n%2 else (4,31))],'t'); return c
def walk(n):
    c=blank(); s=[(0,0,0,0),(-2,1,2,-1),(0,0,0,0),(2,-1,-2,1)][n]; up=[(0,1,1,0),(0,0,0,0),(1,0,0,1),(0,0,0,0)][n]; b=n%2
    put(c,TAIL_WALK[b],2,13-b)
    legs=[(8,1),(23,1),(4,0),(19,0)]; near='#ooo#\n'+LEG.strip('\n')
    for i in (0,1): put(c,LEG,legs[i][0]+s[i],28-up[i],dark=True)
    put(c,WALK,2,20-b)
    for i in (2,3): put(c,near if not up[i] else LEG,legs[i][0]+s[i],27 if not up[i] else 27-0*up[i])
    put(c,'\n'.join(['#RRRRRRRRRRR#','.#rRRRyyRRr#.','..#rRRRRRr#..','...##rrr##...']),17,21-b)
    return head(c,14,5+b)
def sleep(n=0):
    c=blank(); put(c,CURL,1,20); head(c,13,17,'none','shut','neutral'); put(c,EAR_DOWN,10,18); put(c,EAR_DOWN,29,18,True)
    if n: put(c,ZED.replace('v','T'),4,13); put(c,ZED.replace('v','t'),9,7)
    return c
def rest(t):
    c=blank(); put(c,CURL,2,20); put(c,'#RRRRRRRRRRRRRR#\n.#rRRRRyyRRRRr#',18,31-t); head(c,16,15+t,'up','happy','neutral')
    put(c,CUP,1,25); put(c,STEAM[t],2,13); return c
def prop(c,t,x,y): return put(c,t,x,y)
def frames():
    f={'sit':sit(),'blink':sit(eyes='shut'),'happy1':sit(eyes='happy',mouth='smile'),'happy2':sit(eyes='happy',mouth='smile',tail=1,bob=1),
       'cry1':cry(0),'cry2':cry(1),'cry3':cry(2),'cry4':cry(3),'sob1':cry(0,True),'sob2':cry(1,True),'walk1':walk(0),'walk2':walk(1),'walk3':walk(2),'walk4':walk(3),'nap':sleep(),'nap2':sleep(1)}
    for i in (1,2):
        t=i-1
        f[f'water{i}']=prop(sit(mouth='neutral',tail=t),BOWL,9,27)
        f[f'break{i}']=rest(t)
        c=sit(tail=t,mouth='none',eyes='open'); put(c,WEIGHT,6,15+t); f[f'gym{i}']=c
        f[f'alarm{i}']=prop(sit(tail=t),BELL,12+t,24)
    c=[r[:] for r in f['happy1']]; put(c,HEART,0,2); f['love']=c
    return f
def hexrgb(s): return tuple(int(s[q:q+2],16) for q in (0,2,4))
def outline(c):  # a light rim, so he stands out on dark wallpapers
    o=[r[:] for r in c]
    for y in range(H):
        for x in range(W):
            if c[y][x]=='.' and any(0<=x+a<W and 0<=y+b<H and c[y+b][x+a] not in '.tTxf' for a,b in ((1,0),(-1,0),(0,1),(0,-1))): o[y][x]='~'
    return o
def paint(c,S,bg=None,rim=None):
    from PIL import Image
    im=Image.new('RGBA',(W*S,H*S),hexrgb(bg)+(255,) if bg else (0,0,0,0))
    if rim: c=outline(c)
    for y in range(H):
        for x in range(W):
            ch=c[y][x]
            if ch!='.': im.paste(hexrgb(rim if ch=='~' else PAL[ch])+(255,),(x*S,y*S,(x+1)*S,(y+1)*S))
    return im
# What the app uses. Names with a number after them are animations.
APP=[('SIT',['sit']),('BLINK',['blink']),('HAPPY',['happy1','happy2']),('CRY',['cry1','cry2','cry3','cry4']),('SOB',['sob1','sob2']),
     ('WALK',['walk1','walk2','walk3','walk4']),('NAP',['nap2']),('WATER',['water1','water2']),('BREAK',['break1','break2']),
     ('GYM',['gym1','gym2']),('BELL',['alarm1','alarm2']),('LOVE',['love'])]
KEYS='.'+''.join(PAL)
def pack(c):  # one byte: how many equal pixels (1 to 8), and which colour
    flat=''.join(''.join(r) for r in c); out=[]; i=0
    while i<len(flat):
        n=1
        while n<8 and i+n<len(flat) and flat[i+n]==flat[i]: n+=1
        out.append((n-1)<<5|KEYS.index(flat[i])); i+=n
    return out
def build(repo):
    import json,os
    from PIL import Image
    F=frames(); data=[]; at=[]; names=[]; js={}
    for n,fr in APP:
        names.append(f'A_{n} = {len(at)}'); js[n]=[]
        for k in fr: at.append(len(data)); data+=pack(F[k]); js[n].append(pack(F[k]))
    at.append(len(data)); assert len(KEYS)<=32,len(KEYS)
    h='// Made by art/gogo.py. Do not edit by hand.\n#pragma once\n'
    h+=f'enum {{ ART_W = {W}, ART_H = {H}, {", ".join(names)} }};\n'
    h+='static const DWORD ART_COLOUR[] = {0, '+', '.join('0xff'+PAL[k] for k in KEYS[1:])+'};\n'
    h+=f'enum {{ ART_SCARF = {KEYS.index("R")}, ART_SCARF_DARK = {KEYS.index("r")}, ART_LOOSE = {" | ".join("1u << %d"%KEYS.index(k) for k in "tTxf")} }}; // loose: tears, hearts and steam get no rim\n'
    h+='static const unsigned short ART_AT[] = {'+', '.join(map(str,at))+'};\nstatic const unsigned char ART[] = {\n'
    for i in range(0,len(data),32): h+=' '+','.join(map(str,data[i:i+32]))+',\n'
    open(os.path.join(repo,'src/gogo_art.h'),'w').write(h+'};\n')
    open(os.path.join(repo,'docs/gogo.js'),'w').write('// Made by art/gogo.py: the same pixels as in the app.\nconst GOGO='+json.dumps({'w':W,'h':H,'colour':['']+['#'+PAL[k] for k in KEYS[1:]],'scarf':[KEYS.index('R'),KEYS.index('r')],'loose':[KEYS.index(k) for k in 'tTxf'],'art':js},separators=(',',':'))+';\n')
    face=[r[5:31] for r in F['happy1'][0:24]]; full=blank(); 
    im=Image.new('RGBA',(26,26),(0,0,0,0))
    for y,r in enumerate(face):
        for x,ch in enumerate(r):
            if ch!='.' and not (y>19 and (x>20 or x<3)) and not (y>21 and ch in 'cos'): im.putpixel((x,y+1),hexrgb(PAL[ch])+(255,))
    big=im.resize((260,260),Image.NEAREST).crop((2,2,258,258)); sizes=[16,20,24,32,40,48,64,256]
    big.save(os.path.join(repo,'src/gogo.ico'),sizes=[(z,z) for z in sizes],append_images=[big.resize((z,z),Image.LANCZOS) for z in sizes[:-1]])
    def gif(name,seq,S=4): # small animations for the README, with a rim, so they show on light and dark pages
        col=[(0,0,0)]+[hexrgb(PAL[k]) for k in KEYS[1:]]+[hexrgb('fff3df')]; pal=[v for c in col for v in c]+[0]*(3*(64-len(col))); ims=[]
        for k,_ in seq:
            big=[['.']*(W+2)]+[['.']+r+['.'] for r in F[k]]+[['.']*(W+2)]; q=Image.new('P',(W+2,H+2),0); q.putpalette(pal)
            solid=lambda x,y: 0<=x<W+2 and 0<=y<H+2 and big[y][x] not in '.tTxf'
            for y in range(H+2):
                for x in range(W+2):
                    ch=big[y][x]; v=KEYS.index(ch) if ch!='.' else len(KEYS) if solid(x-1,y) or solid(x+1,y) or solid(x,y-1) or solid(x,y+1) else 0
                    if v: q.putpixel((x,y),v)
            ims.append(q.resize(((W+2)*S,(H+2)*S),Image.NEAREST))
        ims[0].save(os.path.join(repo,'docs',name),save_all=True,append_images=ims[1:],duration=[d for _,d in seq],loop=0,transparency=0,disposal=2,optimize=False)
    A=lambda n,d,r:[(n+str(i),d) for _ in range(r) for i in (1,2)]
    gif('gogo.gif',[('sit',900),('blink',130),('sit',500)]+A('happy',170,5)+[('sit',400)]+[(f'walk{i}',110) for _ in range(5) for i in (1,2,3,4)]+[('sit',300)]+A('gym',320,3)+A('water',420,2)+[('love',700)]+A('happy',170,2),6)
    gif('smile.gif',A('happy',170,3)+[('love',700)]); gif('cry.gif',[(f'cry{i}',150) for _ in range(3) for i in (1,2,3,4)]+A('sob',190,3)); gif('water.gif',A('water',420,1)); gif('break.gif',A('break',520,1)); gif('gym.gif',A('gym',320,1)); gif('nap.gif',[('nap2',1200),('nap',900)])
    print(len(at)-1,'frames',len(data),'bytes',os.path.getsize(os.path.join(repo,'src/gogo.ico')),'icon'); big.save('/tmp/icon.png')
if __name__=='__main__':
    import sys
    if len(sys.argv)>1: build(sys.argv[1])
    else:
        from PIL import Image
        F=frames(); S=7; per=8; n=len(F); rows=(n+per-1)//per; im=Image.new('RGB',(per*W*S,rows*H*S))
        for i,(k,c) in enumerate(F.items()): bg='2a1c5c' if (i//per)%2==0 else 'dff0e6'; im.paste(paint(c,S,bg,'fff3df' if bg=='2a1c5c' else None).convert('RGB'),(i%per*W*S,i//per*H*S))
        im.save('sheet.png'); print(im.size,list(F))
