import sys
from PIL import Image, ImageDraw
rows = {}
for line in open(sys.argv[1]):
    p = line.split(); rows.setdefault(p[0], []).append([int(v) for v in p[1:]])
picks = {"blink":[5,14,16,18,22,30,46,80,100],"surprised":[0,2,4,6,8,30,63,70,80],
 "happy":[5,12,16,20,30,38,45,60,100],"look":[5,20,40,50,70,80,100,105,110],
 "heart":[5,10,16,32,38,50,60,90,110],"dizzy":[3,6,9,12,15,50,53,80,110],
 "sparkle":[5,15,30,50,69,75,85,95,110],
 "glance":[5,20,30,50,90,130,150,175,200],
 "glance-dark":[5,20,50,120,140,180,240,300,340]}
C=8; cell=5*C+10
img=Image.new("RGB",(80+9*cell,len(picks)*cell+4),(0,0,0)); d=ImageDraw.Draw(img)
for r,(name,ts) in enumerate(picks.items()):
    d.text((2,r*cell+15),name,fill=(200,200,200))
    for c,t in enumerate(ts):
        f=rows[name][t]; ox=80+c*cell; oy=r*cell+4
        for y in range(5):
            for x in range(5):
                v=f[y*5+x]; col=(v,int(v*0.75),int(v*0.15)) if not((y in(0,4))and(x in(0,4))) else (25,25,25)
                d.rectangle([ox+x*C,oy+y*C,ox+x*C+C-2,oy+y*C+C-2],fill=col)
        d.text((ox,oy+5*C),str(t),fill=(120,120,120))
img=img.resize((img.width*2,img.height*2),Image.NEAREST); img.save("out/sheet.png")
