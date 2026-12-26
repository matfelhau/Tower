"""Henter instrumentopptakene musikken lages av (VSCO 2 Community Edition, CC0) til instruments/. Bare nødvendig for å lage musikken på nytt."""
import base64, hashlib, io, os, tarfile, urllib.request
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
