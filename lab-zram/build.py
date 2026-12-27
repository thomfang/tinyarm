"""Linux host only for --build. Default: offline preflight from fork config."""
import hashlib,pathlib,sys,re,zlib,os
H=pathlib.Path(__file__).resolve().parent
BASE='ab4d70a7f680307abc0c192b7d8f9795bda1e73454592360079c2f59a2a78024'
TAR='59e4a4492710120c2bbbb4308a230137d40e5c3addfda656ef443153f02c5db6'
KEEP='ARM64 ARM64_4K_PAGES BLOCK SYSFS MMU SYSCTL DEVTMPFS EXT4_FS OVERLAY_FS ISO9660_FS VIRTIO_BLK VIRTIO_NET VIRTIO_CONSOLE NET_9P_VIRTIO 9P_FS IKCONFIG IKCONFIG_PROC'.split()
ADD='SWAP ZRAM ZRAM_BACKEND_LZ4 ZRAM_DEF_COMP_LZ4'.split()
OFF='ZRAM_WRITEBACK ZRAM_MULTI_COMP ZSWAP MODULES MEMORY_HOTPLUG VIRTIO_BALLOON VIRTIO_MEM LOCALVERSION_AUTO'.split()
def check(test,label):
 if not test: raise ValueError(label)
def has(c,k):return 'CONFIG_'+k+'=y' in c.splitlines()
def validate(c,post):
 for k in KEEP+ADD+(['ZSMALLOC','LZ4_COMPRESS','LZ4_DECOMPRESS'] if post else []):check(has(c,k),'missing '+k)
 for k in OFF:check(not re.search(r'^CONFIG_'+k+r'=[ym]$',c,re.M),'unexpected '+k)
 check('CONFIG_LOCALVERSION="-microterm.zram1"' in c.splitlines(),'version')
 if post:check('CONFIG_ZRAM_DEF_COMP="lz4"' in c.splitlines(),'compressor')
def generate():
 raw=(H.parent/'layers-converter/assets/config/tinyarm/linux_arm64_config').read_bytes();check(hashlib.sha256(raw).hexdigest()==BASE,'baseline');c=raw.decode()
 for k in ADD+OFF+['LOCALVERSION']:c=re.sub(r'^(?:# )?CONFIG_'+k+r'(?:=.*| is not set)\n','',c,flags=re.M)
 c+='CONFIG_LOCALVERSION="-microterm.zram1"\n'+''.join('CONFIG_'+k+'=y\n' for k in ADD)+''.join('# CONFIG_'+k+' is not set\n' for k in OFF);validate(c,False);return c
def build(c,out):
 import subprocess
 out.mkdir(exist_ok=False);src=out/'linux-7.4';tar=out/'linux-7.4.tar.xz';run=subprocess.run
 run(['curl','--fail','-SL','--proto','=https','--proto-redir','=https','--retry','2','https://cdn.kernel.org/pub/linux/kernel/v7.x/linux-7.4.tar.xz','-o',str(tar)],check=True)
 with tar.open('rb') as f:check(hashlib.file_digest(f,'sha256').hexdigest()==TAR,'linux tarball')
 run(['tar','-xJf',str(tar),'-C',str(out)],check=True);(src/'.config').write_text(c)
 env=dict(os.environ,ARCH='arm64',CROSS_COMPILE='aarch64-linux-gnu-',KBUILD_BUILD_USER='microterm',KBUILD_BUILD_HOST='zram-lab',KBUILD_BUILD_TIMESTAMP='2026-12-01 00:00:00 UTC',KBUILD_BUILD_VERSION='1')
 for target in ('olddefconfig','Image'):
  run(['make','-j4',target],env=env,cwd=src,check=True);validate((src/'.config').read_text(),True)
 image=(src/'arch/arm64/boot/Image').read_bytes();check(image[56:60]==b'ARM\x64','arm64 header');a=image.index(b'IKCFG_ST')+8;b=image.index(b'IKCFG_ED',a);effective=zlib.decompress(image[a:b],31);validate(effective.decode(),True);check(effective==(src/'.config').read_bytes(),'embedded config')
 (out/'bzImage').write_bytes(image);(out/'effective.config').write_bytes(effective);print('built',len(image),hashlib.sha256(image).hexdigest())
if __name__=='__main__':
 c=generate()
 if len(sys.argv)==3 and sys.argv[1]=='--build':build(c,pathlib.Path(sys.argv[2]).resolve())
 elif len(sys.argv)==1:
  for option in KEEP+ADD:
   try:validate(c.replace('CONFIG_'+option+'=y\n',''),False)
   except ValueError:continue
   raise ValueError('negative test '+option)
  print('preflight only:',len(KEEP),'required base options;',len(ADD),'additions;',len(OFF),'exclusions;',len(KEEP+ADD),'negative tests passed');(H/'requested.config').write_text(c)
 else:raise SystemExit('usage: build.py [--build NEW_OUTPUT_DIRECTORY]')
