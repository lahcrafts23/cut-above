"""Takes the render grain out of everything that is not fur: python clean.py in_dir out_dir   (bpy's python, for its denoiser).
Needs the .way.png beside each picture, whose alpha says where the fur is. Pictures without one are only copied."""
import sys,os,glob,shutil,ctypes as C,numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter,minimum_filter
L=C.CDLL(glob.glob(sys.prefix+'/lib/python3*/site-packages/bpy/lib/libOpenImageDenoise.so*')[0])
P,Z=C.c_void_p,C.c_size_t
L.oidnNewDevice.restype=P;L.oidnNewDevice.argtypes=[C.c_int];L.oidnCommitDevice.argtypes=[P];L.oidnNewFilter.restype=P;L.oidnNewFilter.argtypes=[P,C.c_char_p]
L.oidnSetSharedFilterImage.argtypes=[P,C.c_char_p,P,C.c_int,Z,Z,Z,Z,Z];L.oidnSetFilterBool.argtypes=[P,C.c_char_p,C.c_bool];L.oidnCommitFilter.argtypes=[P];L.oidnExecuteFilter.argtypes=[P];L.oidnReleaseFilter.argtypes=[P]
L.oidnGetDeviceError.argtypes=[P,C.POINTER(C.c_char_p)];L.oidnSetDeviceInt.argtypes=[P,C.c_char_p,C.c_int]
D=L.oidnNewDevice(1);L.oidnSetDeviceInt(D,b'numThreads',2);L.oidnCommitDevice(D)
def denoise(a):
    a=np.ascontiguousarray(a,np.float32);o=np.zeros_like(a);h,w=a.shape[:2];f=L.oidnNewFilter(D,b'RT')
    for n,x in((b'color',a),(b'output',o)):L.oidnSetSharedFilterImage(f,n,x.ctypes.data,3,w,h,0,0,0)
    L.oidnSetFilterBool(f,b'srgb',True);L.oidnCommitFilter(f);L.oidnExecuteFilter(f);L.oidnReleaseFilter(f);e=C.c_char_p()
    if L.oidnGetDeviceError(D,C.byref(e)):raise SystemExit(e.value)
    return o
def clean(f,out):
    way=f+'.way.png'
    if not os.path.exists(way):return shutil.copy(f,out)
    a=np.array(Image.open(f).convert('RGBA')).astype(np.float32)/255;al=a[...,3:];h,w=a.shape[:2]
    m=np.array(Image.open(way).convert('RGBA').getchannel('A').resize((w,h),Image.BILINEAR)).astype(np.float32)/255
    bare=np.clip(1.6-gaussian_filter(m,2.2)*5,0,1)*(gaussian_filter(m,2.2)<.32);bare=np.minimum(bare,1);bare=gaussian_filter(minimum_filter(bare,3),1.0)[...,None]
    d=denoise(a[...,:3]*al+(1-al)*.2);d=np.where(al>.02,(d-(1-al)*.2)/np.maximum(al,.02),a[...,:3]).clip(0,1)
    r=a.copy();r[...,:3]=a[...,:3]*(1-bare)+d*bare;Image.fromarray((r*255+.5).astype(np.uint8)).save(out)
i,o=sys.argv[1:3];os.makedirs(o,exist_ok=True)
only=sys.argv[3].split(',') if len(sys.argv)>3 else None
for f in sorted(glob.glob(i+'/*.png')):
    n=os.path.basename(f)
    if n.endswith('.way.png') or only and n[:-4] not in only:continue
    clean(f,o+'/'+n)
print('clean',o)
