import re, unittest, zipfile, io
from pathlib import Path
from xml.etree import ElementTree as ET
from PIL import Image
N=Path(__file__).resolve().parents[1]
class Resources(unittest.TestCase):
 def test_layout(self):
  app=ET.parse(N/'tools/layouts/MEthanol.xml').getroot().find('pluginApp')
  acts={int(x.get('id')) for x in app.find('actions')};models={int(x.get('id')) for x in app.find('models')};pages={int(x.get('id')) for x in app.find('hmiStates')}
  self.assertEqual(len(acts),len(app.find('actions')));self.assertEqual(len(models),len(app.find('models')));self.assertEqual(pages,{100,196,520,521,522,523})
  self.assertTrue(set(range(1000,1029))<=acts);self.assertTrue(set(range(1100,1106))<=acts)
  for e in app.iter():
   for attr,pool in [('action',acts),('selectAction',acts),('model',models),('imageModel',models),('target',pages),('parentId',pages),('previewModel',models),('previewState',pages)]:
    if e.get(attr):self.assertIn(int(e.get(attr)),pool)
  page=app.find("hmiStates/hmiState[@id='100']/components");buttons=page.findall('button');self.assertEqual(len(buttons),6)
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
   preview=app.find("hmiStates/hmiState[@id='196']/components/image")
   props={x.get('id'):x.get('value') for x in preview.iter('property')}
   self.assertEqual((props['9'],props['10']),('549','484'))
if __name__=='__main__':unittest.main()
