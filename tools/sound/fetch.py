"""Henter instrumentopptakene musikken lages av (VSCO 2 Community Edition og VCSL, begge CC0) til instruments/. Bare nødvendig for å lage musikken på nytt."""
import base64, hashlib, io, os, subprocess, tarfile, urllib.request
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, 'instruments')
PACKS = {
    'strings': ('https://registry.npmjs.org/@minicut/music-samples-2/-/music-samples-2-1.0.0.tgz', 'sha512-TETf6WB3y8GYYPDMOE9NWZjXsg4coqSOfr/5USmDjRxztzfD6Kf5obuZlKy5IKbKrjhLwyaWUKr6p9wy3tIeIQ=='),
    'brass': ('https://registry.npmjs.org/@minicut/music-samples-1/-/music-samples-1-1.0.0.tgz', 'sha512-DIUjmXIgTzib3fxJ4sHPWRfDsabTB/ye+DY3o0rb/wABJPyKmoWFsY6pDMICWDwNq3bVhJx/UpuJ9BViWxrZcg=='),
    'orchestra': ('https://registry.npmjs.org/tiny-orchestra/-/tiny-orchestra-0.2.0.tgz', 'sha512-k7TuzY9s9ArGUY2pE/quv69q26BiJ60E3N8gyMrf5UFrGQa/NwnV8+J3mGiBLHqirk0T1JumHfC7w7KbPAWCxQ=='),
}
for name, (url, want) in PACKS.items():
    d = os.path.join(OUT, name)
    if os.path.isdir(d): continue
    raw = urllib.request.urlopen(url).read()
    if 'sha512-' + base64.b64encode(hashlib.sha512(raw).digest()).decode() != want: raise SystemExit(f'{name}: filen er endret siden sist')
    with tarfile.open(fileobj=io.BytesIO(raw)) as t: t.extractall(d, filter='data')
    print('hentet', name)

# Kirkeorgel, rørklokker, vinglass og psalter. Git kontrollerer selv at filene er de samme som i denne utgaven
VCSL, COMMIT = 'https://github.com/sgossner/VCSL', '2a79b53be5a3b8d273bdc9491a6dc3e129cf3dd1'
WANT = ['Aerophones/Edge-blown Aerophones/Pipe Organ', 'Idiophones/Struck Idiophones/Tubular Bells 1', 'Idiophones/Friction Idiophones/Wine Glasses/Sustains', 'Chordophones/Zithers/Psaltery, Bowed and Plucked/LongBow']
d = os.path.join(OUT, 'vcsl')
if not os.path.isdir(os.path.join(d, 'Aerophones')):
    git = lambda *a: subprocess.run(['git', '-C', d, '-c', 'gc.auto=0', *a], check=True)
    os.makedirs(d, exist_ok=True); git('init', '-q'); git('fetch', '-q', '--depth', '1', '--filter=blob:none', VCSL, COMMIT)
    git('config', 'remote.origin.url', VCSL); git('config', 'remote.origin.promisor', 'true'); git('checkout', '-q', COMMIT, '--', *WANT); print('hentet vcsl')
