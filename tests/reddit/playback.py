"""App e player reais; só HTTPS e a pressão inicial vêm da fixture local."""
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from PIL import Image
root=Path(__file__).resolve().parents[2]
base=Path(sys.argv[1]).resolve();assets=base/'assets';assets.mkdir(parents=True,exist_ok=True)
for font in (root/'client/assets').glob('inter-*.ttf'):shutil.copy(font,assets)
(assets/'settings.txt').write_text('lang=pt\nserver=off\nsound=tv\nvideo_mode=1080p30\noutput_height=720\n')
proofs=base/'proofs';proofs.mkdir(exist_ok=True)
def run(name,ms,**extra):
    # Isola sessões diferentes, mas conserva o cache durante seeks da mesma sessão.
    with tempfile.TemporaryDirectory(prefix=f'.{name}-',dir=base) as temporary:
        case_assets=Path(temporary)
        for source in [*assets.glob('inter-*.ttf'),assets/'settings.txt',assets/'board-sim.txt']:
            if source.is_file():shutil.copy(source,case_assets)
        (case_assets/'local-library.json').write_text('{"version":1,"later":[],"history":[]}\n')
        env={**os.environ,'HOME':str(base),'XDG_CACHE_HOME':str(base/'cache'),'SDL_VIDEO_DRIVER':'offscreen','SDL_AUDIO_DRIVER':'dummy','XT_CAST_DISABLE':'1','XT_ASSETS':str(case_assets),'XT_QUALITY_FIXTURES':str(base/'media'),'XT_PLAY':'4p_9OPKgcDE','XT_SHOT':str(proofs/(name+'.ppm')),'XT_SHOT_MS':str(ms),**extra}
        env['XT_TEST_EXIT_ON_STARTUP_ERROR']='1'
        for key in ('XT_YT_REPLAY','XT_CATALOG_REPLAY','XT_SERVER'):env.pop(key,None)
        try:
            result=subprocess.run([str(root/'client/build/tube360-quality-fixture')],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=ms/1000+40)
        except subprocess.TimeoutExpired as exc:
            partial=exc.stdout or b''
            log=partial.decode(errors='replace') if isinstance(partial,bytes) else str(partial)
            (proofs/(name+'.log')).write_text(log)
            raise AssertionError(f'{name} fixture timed out after {exc.timeout}s; partial player output follows:\n{log[-10000:]}') from exc
        log=result.stdout.decode(errors='replace');(proofs/(name+'.log')).write_text(log)
        assert result.returncode==0,(name,result.returncode,log[-2000:])
        image=proofs/(name+'.ppm');assert image.exists(),name
        with Image.open(image) as im:im.save(proofs/(name+'.png'))
        image.unlink()
        return log
requested=sys.argv[2:] or ['recovery','recovery-seek','stall-watchdog','stall-audio','preview','release','paused']
if 'recovery' in requested:
    log=run('recovery',65000,XT_QUALITY_SLOW_MS='2000',XT_QUALITY_RECOVER_MS='25000')
    down=re.search(r'fonte 1080p.* -> 720p',log);up=re.search(r'fonte 720p.* -> 1080p',log)
    assert down and up and down.start()<up.start(),'expected 1080 -> 720 -> 1080\n'+log[-6000:]
    assert log.count('console: MP4')==1,'source adaptation restarted whole playback'
    assert 'decod: falha' not in log
    print('PASS real player: 1080 -> 720 -> 1080; AAC/queue retained',flush=True)
    for line in log.splitlines():
        if 'motivo=' in line or 'folga estavel' in line:print(line,flush=True)
if 'recovery-seek' in requested:
    log=run('recovery-after-seek',65000,XT_QUALITY_SLOW_MS='2000',XT_QUALITY_RECOVER_MS='25000',XT_KEYS_MS='7000',XT_KEYS='..l..')
    assert 'busca: soltou em 0.000' in log,log[-3000:]
    assert re.search(r'cache: video [1-9]\d* pedacos do disco',log.split('busca: soltou em 0.000',1)[1]),'seek did not reuse video cache'
    assert re.search(r'fonte 720p.* -> 1080p',log),'cached seek lost original quality ceiling\n'+log[-4000:]
    print('PASS real player: cached seek at reduced quality still returns to 1080',flush=True)
if 'stall-watchdog' in requested:
    log=run('stall-watchdog',20000,XT_TEST_FAULT='freeze',XT_TEST_FAULT_AT='2')
    assert 'teste: congelando a decodificacao' in log,log[-3000:]
    restart=re.search(r'console: recuperacao \d+ \(congelado\)',log)
    assert restart,'frozen direct video did not trigger recovery\n'+log[-4000:]
    assert 'recuperacao primeiro quadro' in log[restart.end():],'no video frame after decoder recovery\n'+log[-4000:]
    print('PASS real player: frozen decoder restarts and presents a frame',flush=True)
if 'stall-audio' in requested:
    log=run('stall-audio',20000,XT_TEST_FAULT='video-freeze',XT_TEST_FAULT_AT='2')
    assert 'teste: congelando somente o video' in log,log[-4000:]
    restart=re.search(r'console: recuperacao \d+ \(congelado\)',log)
    assert restart,'video freeze with audio did not trigger recovery\n'+log[-4000:]
    before=log[:restart.start()]
    clocks=[int(ms) for ms in re.findall(r'teste: video parado; audio amostras=\d+ relogio_ms=(\d+) audivel=1',before)]
    assert len(clocks)>=2 and max(clocks)-min(clocks)>=1000,'audio clock did not advance during video freeze\n'+before[-4000:]
    assert 'recuperacao primeiro quadro' in log[restart.end():],'no video frame after audio-only stall recovery\n'+log[-4000:]
    print('PASS real player: video freezes while audio advances; watchdog restarts video',flush=True)
if 'preview' in requested:
    log=run('seek-preview',5300,XT_KEYS_MS='700',XT_KEYS='....rrrr.')
    assert 'busca: segurando 1' in log and 'busca: soltou' not in log,log[-3000:]
    print('PASS held trigger: preview captured before release',flush=True)
if 'release' in requested:
    log=run('seek-release',9000,XT_KEYS_MS='700',XT_KEYS='....rrrr.')
    seeks=re.findall(r'busca: soltou em ([\d.]+)',log)
    assert len(seeks)==1 and float(seeks[0])>25,seeks
    capture=re.search(r'captura:.*posição ([\d.]+)',log)
    assert capture and float(capture[1])>=float(seeks[0]),'playback did not reach seek target\n'+log[-4000:]
    print('PASS held trigger: seek reaches target',seeks[0],'and advances to',capture[1],flush=True)
if 'paused' in requested:
    log=run('seek-paused',9000,XT_KEYS_MS='700',XT_KEYS='...Arrrr.')
    seeks=re.findall(r'busca: soltou em ([\d.]+)',log)
    assert len(seeks)==1 and 'pause=1' in log,log[-3000:]
    capture=re.search(r'captura:.*posição ([\d.]+)',log)
    assert capture and abs(float(capture[1])-float(seeks[0]))<.2,'paused release advanced clock'
    print('PASS paused trigger: release preserves pause at',seeks[0],flush=True)
