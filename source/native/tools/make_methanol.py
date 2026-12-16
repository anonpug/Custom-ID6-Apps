#!/usr/bin/env python3
"""Generate MEthanol design XML and artwork; --pack uses upstream full-screen tools.
Pack builds are isolated in build-me/pack. No fonts are distributed."""
import argparse, io, math, zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
from PIL import Image, ImageDraw, ImageFont
NATIVE=Path(__file__).resolve().parents[1]
APP='MEthanol'; BG=(13,16,19,255); PANEL=(26,31,35,255); STROKE=(63,72,79,255); WHITE=(239,243,247,255); MUTED=(166,176,185,255); CYAN=(116,205,239,255); ORANGE=(255,168,76,255)
# x, y, width, height, font size, bold, color, alignment
LABELS=[(85,168,285,94,77,True,WHITE,1),(85,301,285,39,28,True,WHITE,1),(477,130,310,130,84,True,WHITE,1),(464,280,337,35,23,False,MUTED,1),(464,319,337,34,24,False,WHITE,1),(871,138,344,55,49,True,CYAN,2),(871,242,344,55,49,True,WHITE,2),(871,317,344,33,26,True,WHITE,2),(35,438,950,37,22,False,WHITE,0),(750,5,490,37,19,False,MUTED,2)]
PRESETS=['E30','E40','E50','E60','E85','Custom']
ACTIONS=['E30','E40','E50','E60','E85','Lock pre-refueling plan','Reset plan / new fueling','Target -1%','Target +1%','Flex fuel -1%','Flex fuel +1%','Gasoline -1%','Gasoline +1%','Tank capacity -','Tank capacity +','Manual remaining fuel -','Manual remaining fuel +','Manual ethanol -1%','Manual ethanol +1%','Fill amount -','Fill amount +','Toggle gallons / liters','Toggle ethanol source','Toggle fuel level source','Confirm measured ethanol (no override)','Confirm pump compositions','Confirm tank and remaining fuel','Tank capacity coarse -','Tank capacity coarse +','Full tank','Partial fill','Minimum fill','Tolerance -1 pp','Tolerance +1 pp','Use nearest achievable target'] + [f'{verb} fuel profile {i}' for i in range(1,4) for verb in ('Load','Save')] + [f'{verb} target {i}' for i in range(1,4) for verb in ('Load','Save')] + ['Start post-fill verification','Save verified reading','Mark fill unverified','Previous fill','Next fill','Use suggested capacity']
def font(size,bold=False):
    try:
        from system_fonts import FONTS
        return ImageFont.truetype(str(FONTS/('arialbd.ttf' if bold else 'arial.ttf')),size)
    except (ImportError,OSError):
        return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
def text(draw,xy,s,size=22,fill=WHITE,anchor='mm',bold=False):draw.text(xy,s,font=font(size,bold),fill=fill,anchor=anchor)
def bg():
    im=Image.new('RGBA',(1280,480),BG);d=ImageDraw.Draw(im)
    for l,r in ((36,420),(435,830),(845,1244)):d.rounded_rectangle((l,56,r,360),radius=5,fill=PANEL,outline=STROKE,width=1)
    for x,s in ((228,'CURRENT ETHANOL'),(632,'TARGET BLEND'),(1044,'ADD FUEL')):text(d,(x,82),s,22,MUTED)
    d.rounded_rectangle((475,115,790,269),radius=4,fill=(34,40,44,255),outline=STROKE)
    text(d,(228,293),'EST. FUEL REMAINING',16,MUTED);text(d,(632,308),'TANK CAPACITY',15,MUTED)
    text(d,(870,118),'FLEX FUEL',19,MUTED,'lm');text(d,(870,223),'GASOLINE',19,MUTED,'lm');text(d,(870,334),'TOTAL ADD',18,MUTED,'lm')
    d.line((870,204,1218,204),fill=STROKE);d.line((0,433,1280,433),fill=STROKE)
    for i,s in enumerate(PRESETS):
        x=36+i*203;d.rounded_rectangle((x,374,x+192,421),radius=4,fill=(35,41,46,255),outline=STROKE);text(d,(x+96,398),s,25,WHITE,bold=True)
    text(d,(1244,457),'OPTION: FUEL SETTINGS',18,MUTED,'rm')
    return im
def gauge(step):
    im=Image.new('RGBA',(246,220));d=ImageDraw.Draw(im)
    for i in range(42):
        a=math.radians(135+i*270/41);p=lambda r:(123+r*math.cos(a),112+r*math.sin(a));d.line((p(88),p(105)),fill=CYAN if i<step else (67,76,84,255),width=6)
    return im
def ring(i):
    im=Image.new('RGBA',(193,48));d=ImageDraw.Draw(im)
    if i&1:d.rounded_rectangle((1,1,191,46),4,outline=ORANGE,width=2)
    if i&2:d.rounded_rectangle((3,3,189,44),4,outline=CYAN,width=3)
    return im
def preview():
    im=Image.new('RGB',(549,484),BG[:3]);d=ImageDraw.Draw(im)
    d.rounded_rectangle((18,18,530,465),radius=12,fill=PANEL[:3],outline=STROKE[:3],width=2)
    for i,c in enumerate(((0,102,177),(0,59,120),(227,38,25))):
        x=45+15*i;d.polygon([(x+12,52),(x+25,52),(x+13,82),(x,82)],fill=c)
    text(d,(100,67),'Ethanol',36,WHITE[:3],'lm',True)
    for i in range(42):
        a=math.radians(135+i*270/41);pt=lambda r:(274+r*math.cos(a),250+r*math.sin(a))
        d.line((pt(111),pt(125)),fill=CYAN[:3] if i<18 else STROKE[:3],width=7)
    text(d,(274,240),'E%',67,WHITE[:3],bold=True)
    text(d,(274,378),'FUEL BLEND',30,WHITE[:3],bold=True)
    text(d,(274,418),'PLAN YOUR MIX',24,MUTED[:3])
    return im.quantize(colors=16)
def trend_background():
    im=Image.new('RGBA',(1040,212),PANEL);d=ImageDraw.Draw(im)
    for y,p in ((18,'100'),(106,'50'),(194,'0')):
        d.line((70,y,1012,y),fill=STROKE,width=2);text(d,(15,y),p,18,MUTED,'lm')
    return im
def trend_bar(step):
    im=Image.new('RGBA',(55,176));d=ImageDraw.Draw(im)
    if step>=0:
        h=max(2,round(step*176/20));d.rectangle((10,176-h,44,175),fill=CYAN)
    return im
def prop(parent,x,y,w,h,image=False):
    p=ET.SubElement(parent,'properties')
    for k,v in [(20,x),(21,y),(9,w),(10,h)]+([(2,'false'),(3,'true')] if image else []):ET.SubElement(p,'property',id=str(k),value=str(v))
def gen_xml():
    root=ET.Element('pluginApps');a=ET.SubElement(root,'pluginApp',applicationType='VehicleInformation',applicationWeight='239',text=APP)
    entry=ET.SubElement(a,'entryButton',id='1',action='10',previewModel='950');p=ET.SubElement(entry,'properties');ET.SubElement(p,'property',id='23',value='2')
    acts=ET.SubElement(a,'actions');ET.SubElement(acts,'hmiAction',id='10',target='100')
    for page in range(520,530):ET.SubElement(acts,'hmiAction',id=str(page),target=str(page))
    for i in range(len(ACTIONS)):ET.SubElement(acts,'raAction',id=str(1000+i))
    for i in range(6):ET.SubElement(acts,'raAction',id=str(1100+i))
    models=ET.SubElement(a,'models')
    for i in list(range(300,310))+list(range(400,429)):ET.SubElement(models,'raDataModel',id=str(i),modelType='Richtext')
    for i,pic in [(319,55990),(320,56000),(340,55991)]+[(base+i,56100) for base in (330,350) for i in range(6)]:ET.SubElement(models,'imageIdModel',id=str(i),imageId=str(pic))
    ET.SubElement(models,'raPreviewModel',id='950',modelType='StatePreview',previewState='196')
    ET.SubElement(models,'imageIdModel',id='951',imageId='59000')
    ET.SubElement(models,'imageIdModel',id='449',imageId='58000')
    for i in range(12):ET.SubElement(models,'imageIdModel',id=str(450+i),imageId='58010')
    states=ET.SubElement(a,'hmiStates');page=ET.SubElement(states,'hmiState',id='100',text=APP);opts=ET.SubElement(page,'optionComponents');ET.SubElement(opts,'button',id='30',action='520',text='Fuel settings and plan')
    comp=ET.SubElement(page,'components');cid=200
    def image(model,box):
        nonlocal cid
        el=ET.SubElement(comp,'image',id=str(cid),model=str(model));prop(el,*box,image=True);cid+=1
    image(319,(0,0,1280,480));image(320,(105,99,246,220))
    # Independent layers keep the selected outline visible under rotary focus.
    for i in range(6):image(330+i,(36+i*203,374,193,48))
    for i,(x,y,w,h,*_) in enumerate(LABELS):
        el=ET.SubElement(comp,'label',id=str(cid),model=str(300+i));prop(el,x,y,w,h);cid+=1
    for i in range(6):image(350+i,(36+i*203,374,193,48))
    for i in range(6):
        el=ET.SubElement(comp,'button',id=str(260+i),action=str(1000+i if i<5 else 521),selectAction=str(1100+i),imageModel='340');prop(el,36+i*203,374,193,48)
    cid=700  # Keep settings controls distinct from dashboard buttons 260..265.
    groups=[
      (520,100,'Fuel planner',[(410,[]),(None,[('Plan',521),('Fuel profiles',524),('Vehicle and units',522),('Sources and confirmation',523),('Saved targets',525),('Verify fill',526),('Refueling history',527),('Live data',528)])]),
      (521,520,'Plan',[(405,[29,30,31,19,20]),(400,[7,8]),(411,[32,33]),(412,[34]),(None,[5,6])]),
      (522,520,'Vehicle and units',[(428,[52]),(402,[27,28,13,14]),(406,[21]),(427,[])]),
      (523,520,'Sources and confirmation',[(407,[22]),(404,[17,18]),(408,[23]),(403,[15,16]),(409,[24,25,26])]),
      (524,520,'Fuel profiles',[(401,[9,10,11,12]),(413,[35,36]),(414,[37,38]),(415,[39,40])]),
      (525,520,'Saved targets',[(416,[41,42]),(417,[43,44]),(418,[45,46])]),
      (526,520,'Verify fill',[(419,[]),(420,[]),(421,[47,24,48,49])]),
      (527,520,'Refueling history',[(422,[]),(423,[]),(424,[50,51])]),
      (529,520,'Appearance (reserved)',[(None,[('Back to planner',520)])])]
    for page,parent,name,rows in groups:
        node=ET.SubElement(states,'hmiState',id=str(page),parentId=str(parent),text=name);c=ET.SubElement(node,'components')
        for model,actions in rows:
            if model is not None:ET.SubElement(c,'label',id=str(model),model=str(model))
            for act in actions:
                if isinstance(act,tuple):title,aid=act
                else:title,aid=ACTIONS[act],1000+act
                ET.SubElement(c,'button',id=str(cid),action=str(aid),text=title);cid+=1
    node=ET.SubElement(states,'hmiState',id='528',parentId='520',text='Live data');c=ET.SubElement(node,'components')
    el=ET.SubElement(c,'image',id='970',model='449');prop(el,120,90,1040,212,image=True)
    for i in range(12):
        el=ET.SubElement(c,'image',id=str(971+i),model=str(450+i));prop(el,190+i*77,108,55,176,image=True)
    for i,y in ((425,315),(426,360)):
        el=ET.SubElement(c,'label',id=str(i),model=str(i));prop(el,120,y,1040,38)
    node=ET.SubElement(states,'hmiState',id='196',text='Preview');c=ET.SubElement(node,'components')
    el=ET.SubElement(c,'image',id='960',model='951');prop(el,0,0,549,484,image=True)
    ET.indent(root);return ET.tostring(root,encoding='utf-8',xml_declaration=True)
def generate():
    plugin=NATIVE/'plugin';layouts=NATIVE/'tools'/'layouts';plugin.mkdir(exist_ok=True);layouts.mkdir(exist_ok=True)
    xml=gen_xml();(plugin/f'{APP}.xml').write_bytes(xml);(layouts/f'{APP}.xml').write_bytes(xml)
    with zipfile.ZipFile(plugin/f'{APP}_ALL_Images.zip','w',zipfile.ZIP_DEFLATED) as z:
        def add(id,im):
            b=io.BytesIO();im.save(b,format='PNG',optimize=True);z.writestr(f'{id}.png',b.getvalue())
        add(59000,preview());add(58000,trend_background());add(58010,trend_bar(-1))
        for i in range(21):add(58011+i,trend_bar(i))
        add(55990,bg());add(55991,Image.new('RGBA',(1,1)));add(56000,gauge(0))
        for i in range(43):add(56001+i,gauge(i))
        for i in range(4):add(56100+i,ring(i))
    ids=sorted(list(range(300,310))+[319,320]+list(range(330,336))+list(range(350,356)))
    (NATIVE/'src'/f'dash_models_{APP}.h').write_text('/* Generated by tools/make_methanol.py */\nstatic const unsigned kDashModels[] = {'+', '.join(map(str,ids))+'};\nstatic const unsigned kDashModelCount = '+str(len(ids))+'u;\n')
    return plugin
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--pack',action='store_true');args=p.parse_args()
    if args.pack:
        import make_dash_pack as pack
        import make_accent_maps as accents
        NATIVE=NATIVE/'build-me'/'pack'
        (NATIVE/'src').mkdir(parents=True,exist_ok=True)
        (NATIVE/'tools').mkdir(exist_ok=True)
        pack.NATIVE=pack.plain_page.NATIVE=NATIVE
        pack.plain_page.LAYOUTS=NATIVE/'tools'/'layouts'
    plugin=generate()
    if args.pack:
        pack.APPS[APP]=dict(background=0x0D1013,name='Ethanol',room=False,labels={300+i:(sz,bold,color[:3],'lm',align,None) for i,(_,_,_,_,sz,bold,color,align) in enumerate(LABELS)})
        pack.build(APP);pack.plain(APP)
        # The shared plain-page helper drops all components; keep native invisible preset buttons for rotary navigation.
        raw=ET.parse(NATIVE/'tools'/'layouts'/f'{APP}.xml');dest=plugin/f'{APP}.xml';out=ET.parse(dest)
        query="./pluginApp/hmiStates/hmiState[@id='100']/components"
        old=raw.find(query);new=out.find(query)
        for b in old.findall('button'):new.append(b)
        ET.indent(out);out.write(dest,encoding='utf-8',xml_declaration=True)
        # Development map only. Never overwrite the installed apps' shared map.
        pictures=[(APP,'pak',56101,'g',56100),(APP,'pak',56102,'r',None)]
        mapping,_=accents.build_map(pictures,lambda app,kind:(plugin/accents.file_name(app,kind)).read_bytes())
        (plugin/'accent-apps.map').write_text(mapping,encoding='ascii')
        print(f'Generated development pack and standalone accent map in {plugin}')
    else:print('Generated design XML and artwork only (not the installable full-screen pack).')
