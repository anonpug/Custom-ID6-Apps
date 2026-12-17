import re, unittest, zipfile, io
from pathlib import Path
from xml.etree import ElementTree as ET
from PIL import Image
N=Path(__file__).resolve().parents[1]
class Resources(unittest.TestCase):
 def test_layout(self):
  app=ET.parse(N/'tools/layouts/MEthanol.xml').getroot().find('pluginApp')
  ids=[c.get('id') for c in app.findall('hmiStates/hmiState/components/*')]
  self.assertEqual(len(ids),len(set(ids)))
  acts={int(x.get('id')) for x in app.find('actions')};models={int(x.get('id')) for x in app.find('models')};pages={int(x.get('id')) for x in app.find('hmiStates')}
  self.assertEqual(len(acts),len(app.find('actions')));self.assertEqual(len(models),len(app.find('models')));self.assertEqual(pages,{100,196,*range(520,530)})
  self.assertTrue(set(range(1000,1053))<=acts);self.assertTrue(set(range(1100,1106))<=acts)
  for e in app.iter():
   for attr,pool in [('action',acts),('selectAction',acts),('model',models),('imageModel',models),('target',pages),('parentId',pages),('previewModel',models),('previewState',pages)]:
    if e.get(attr):self.assertIn(int(e.get(attr)),pool)
  page=app.find("hmiStates/hmiState[@id='100']/components");buttons=page.findall('button');self.assertEqual(len(buttons),6)
  self.assertEqual(buttons[-1].get('id'),'265');self.assertEqual(buttons[-1].get('action'),'521')
  slots=set(map(int,re.search(r'\{([^}]+)\}',(N/'src/dash_models_MEthanol.h').read_text()).group(1).split(',')))
  self.assertEqual(slots,{int(x.get('model')) for x in page if x.tag in ('label','image')})
  for e in page:
   p={int(x.get('id')):x.get('value') for x in e.iter('property')};x,y,w,h=map(int,[p[20],p[21],p[9],p[10]]);self.assertTrue(x>=0 and y>=0 and w>0 and h>0 and x+w<=1280 and y+h<=480)
  with zipfile.ZipFile(N/'plugin/MEthanol_ALL_Images.zip') as z:
   self.assertIsNone(z.testzip());names=set(z.namelist());self.assertEqual(len(names),len(z.namelist()))
   for e in app.find('models'):
    if e.get('imageId'):self.assertIn(e.get('imageId')+'.png',names)
   for i in range(56000,56044):self.assertEqual(Image.open(io.BytesIO(z.read(f'{i}.png'))).size,(246,220))
   for i in range(56100,56104):self.assertEqual(Image.open(io.BytesIO(z.read(f'{i}.png'))).size,(193,48))
   self.assertEqual(Image.open(io.BytesIO(z.read('55990.png'))).size,(1280,480))
   self.assertEqual(Image.open(io.BytesIO(z.read('59000.png'))).size,(549,484))
   self.assertEqual(Image.open(io.BytesIO(z.read('58000.png'))).size,(1040,212))
   for i in range(58010,58032):self.assertEqual(Image.open(io.BytesIO(z.read(f'{i}.png'))).size,(55,176))
   chart=app.find("hmiStates/hmiState[@id='528']/components")
   self.assertEqual({int(x.get('model')) for x in chart.findall('image')},{449,*range(450,462)})
   preview=app.find("hmiStates/hmiState[@id='196']/components/image")
   props={x.get('id'):x.get('value') for x in preview.iter('property')}
   self.assertEqual((props['9'],props['10']),('549','484'))
  # Native actions, pages and layout must agree; every new action is reachable.
  native=(N/'src/methanol.cpp').read_text()
  self.assertEqual(set(map(int,re.findall(r'ACT\((\d+)\)',native))),set(range(53)))
  self.assertEqual({int(x.get('action')) for x in app.iter('button') if 1000<=int(x.get('action'))<1100},set(range(1000,1053)))
  pages=list(map(int,re.search(r'kPages\[\]=\{([^}]+)',native)[1].split(',')))
  masks=list(map(int,re.search(r'kActionPages\[\]=\{([^}]+)',native)[1].split(',')))
  expected=[0]*53
  for state in app.find('hmiStates'):
   for button in state.iter('button'):
    action=int(button.get('action'))-1000
    if 0<=action<len(expected):expected[action]|=1<<pages.index(int(state.get('id')))
  self.assertEqual(masks,expected)
  # The right number of handlers alone cannot catch a swapped knob or BACK target.
  self.assertEqual([int(b.get('selectAction')) for b in buttons],list(range(1100,1106)))
  self.assertEqual([int(b.get('action')) for b in buttons],[1000,1001,1002,1003,1004,521])
  destinations={int(a.get('id')):int(a.get('target')) for a in app.find('actions') if a.get('target')}
  states={int(s.get('id')):s for s in app.find('hmiStates')}
  option=states[100].find('optionComponents/button')
  self.assertEqual(destinations[int(option.get('action'))],520)
  self.assertEqual(states[520].get('parentId'),'100')
  categories=[destinations[int(b.get('action'))] for b in states[520].iter('button')]
  self.assertEqual(categories,[521,524,522,523,525,526,527,528])
  for child in categories:self.assertEqual(states[child].get('parentId'),'520')
  self.assertEqual(destinations[521],521)
  groups=re.findall(r'case (\d+): \{\s+const unsigned ids\[\]=\{([^}]+)',native)
  self.assertEqual(len(groups),9)
  for bit,ids in groups:
   page_id=pages[int(bit).bit_length()-1]
   labels=app.findall(f"hmiStates/hmiState[@id='{page_id}']/components/label")
   self.assertEqual(set(map(int,ids.split(','))),{int(e.get('model')) for e in labels})
  self.assertEqual((N/'plugin/MEthanol.xml').read_bytes(),(N/'tools/layouts/MEthanol.xml').read_bytes())
if __name__=='__main__':unittest.main()
