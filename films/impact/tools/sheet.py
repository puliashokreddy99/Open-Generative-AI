import sys,glob
from PIL import Image
fs=sorted(glob.glob(sys.argv[1]));im=[Image.open(f) for f in fs];w,h=im[0].size;c=3
s=Image.new('RGB',(w*c,h*((len(im)+c-1)//c)))
for i,x in enumerate(im):s.paste(x,((i%c)*w,(i//c)*h))
s.save(sys.argv[2])
