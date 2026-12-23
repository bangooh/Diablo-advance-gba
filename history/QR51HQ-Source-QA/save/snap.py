from PIL import Image
import sys
for i in sys.argv[1:]:
 Image.frombytes('RGBA',(240,160),open('shots/'+i+'.rgb','rb').read()).convert('RGB').save(i+'.png')
