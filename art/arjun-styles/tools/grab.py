import sys,subprocess,PIL.Image as I
mode,w,h,out=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
d=subprocess.run(['build/portrait',mode,str(w),str(h)],capture_output=True,check=True).stdout
I.frombytes('RGB',(w,h),d).save(out)
