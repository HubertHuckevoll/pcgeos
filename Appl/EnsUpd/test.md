# Ensemble Update staging tests

Use a disposable PM32 installation for the runtime tests. Build EnsUpd with ENSUPD_ORIGIN set to the quoted HTTPS origin of the test server. Use the standard HTTP URL driver supplied with Ensemble.

Use the current outer launchers and basebox.launch.templ.conf. Check that ENSUPD.VER contains the single ASCII byte 1. In the writable INI file, add ENSROOT=. to the drives list under [hostfs] and use drives.list = merged. The launcher must start Basebox in the Ensemble root. Keep the fixture binaries unchanged.

## 1. Prepare the fixture ZIPs

1. Download `pcgeos-ensemble_nc.zip` for English and `pcgeos-ensemble_german.zip` for German from [PC/GEOS 6.0-beta1](https://github.com/bluewaysw/pcgeos/releases/tag/6.0-beta1). Download `pcgeos-basebox.zip` from [Basebox 2.2-beta1](https://github.com/bluewaysw/pcgeos-basebox/releases/tag/2.2-beta1). Extract each ZIP into its own working directory.
2. From each PC/GEOS asset, copy `ENSEMBLE/FREEGEOS/600BETA1/` twice. Name the copies `GEOS1/` and `GEOS2/`. In each copy, set `versionTag` in `BOOT/NET.INI` to that directory name. Set `languageTag` to `EN` or `DE` and `platform` to `pm32` for the Basebox test installation. Put all three keys under `[system]` and preserve the original INI encoding and line endings. Copy the release’s `ENSEMBLE/SETUP.BAT` for each variant and change its `GSETUP` path to the matching directory under `FREEGEOS/`. Preserve the DOS line endings and the final newline.
3. Copy the Basebox release’s `ENSEMBLE/BASEBOX/202BETA1/` twice. Name the copies `BBX1/` and `BBX2/`. For each variant, render `ENSEMBLE/BASEBOX/ensemble-run.sh` and `ensemble-run.cmd` from the launcher templates in `pcgeos-packaging` that implement `BASEBOX_RELEASE_TAG`. Set their default `BASEBOX_BUILD` to the corresponding directory. Preserve the existing host override and Unix execute permissions.
4. Add `PATCHED.TXT` inside each renamed version directory. Use plain text with the component, upstream release, and fixture tag on separate lines. For example, use `Component=Basebox`, `Source=2.2-beta1`, and `Fixture=BBX2`. Keep the PC/GEOS image, Basebox binaries, and other payload files byte-for-byte identical to their release copies.
5. Create one ZIP per variant with `ENSEMBLE/` at its root. Each PC/GEOS ZIP contains one `FREEGEOS/` version tree and `SETUP.BAT`. Each Basebox ZIP contains one `BASEBOX/` version tree and both Basebox starters under `BASEBOX/`. Include directory entries before their children. Preserve relative paths and Unix file modes when creating the ZIP. Inspect the entries with `unzip -l` and run `unzip -t` on each archive.

Use the names `GEOS1-EN-pm32.zip`, `GEOS2-EN-pm32.zip`, `GEOS1-DE-pm32.zip`, `GEOS2-DE-pm32.zip`, `BBX1.zip`, and `BBX2.zip`. The same Basebox ZIP serves both languages.

For tests of the latest channel, use GEOS3 as the directory and 6.0-beta1 as the release tag. Use beta-2.2 for the Basebox directory and tag. Name the archives 6.0-beta1-EN-pm32.zip, 6.0-beta1-DE-pm32.zip and beta-2.2.zip. Check that the selected scripts use the directories and the requests use the release tags.

## 2. Serve the fixtures over HTTPS

Choose a hostname reachable from the test installation and use a certificate that the test client trusts. Create a staging directory with `public/zips/` and put the fixture ZIPs there. Keep the TLS key outside `public/`.

Save this example as `serve.py` in the staging directory. It uses Python 3 and serves the production paths. `release` selects version 1. `beta` selects version 2. Use `latest` to test the longer tags.

```python
import json
import ssl
import sys
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

origin, cert_file, key_file = sys.argv[1:]
origin = origin.rstrip('/')
public = Path(__file__).resolve().parent / 'public'
versions = {'release': '1', 'beta': '2', 'latest': '3'}


class StagingHandler(SimpleHTTPRequestHandler):
    def do_GET(self):
        request = urlsplit(self.path)
        if request.path.startswith('/zips/'):
            return super().do_GET()

        query = parse_qs(request.query)
        channel = query.get('channel', [''])[0]
        if channel not in versions:
            return self.send_error(400, 'Unknown channel')

        number = versions[channel]
        response = {'channel': channel, 'hash': ''}
        if request.path == '/pcgeos/update/latest':
            language = query.get('language', ['EN'])[0]
            platform = query.get('platform', [''])[0]
            if language not in ('EN', 'DE') or platform != 'pm32':
                return self.send_error(400, 'Unsupported fixture')
            tag = '6.0-beta1' if number == '3' else f'GEOS{number}'
            filename = f'{tag}-{language}-{platform}.zip'
            response['platform'] = platform
            suffix = f'?platform={platform}'
        elif request.path == '/pcgeos-basebox/update/latest':
            tag = 'beta-2.2' if number == '3' else f'BBX{number}'
            filename = f'{tag}.zip'
            suffix = ''
        else:
            return self.send_error(404)

        if not (public / 'zips' / filename).is_file():
            return self.send_error(404, 'Fixture ZIP missing')
        response.update(versionTag=tag, url=f'{origin}/zips/{filename}{suffix}')
        body = json.dumps(response).encode('ascii')
        self.send_response(200)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)


handler = partial(StagingHandler, directory=public)
with ThreadingHTTPServer(('', 8443), handler) as server:
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(cert_file, key_file)
    server.socket = context.wrap_socket(server.socket, server_side=True)
    server.serve_forever()
```

Start the server with `python3 serve.py https://staging.example.net:8443 fullchain.pem privkey.pem`, using your hostname and certificate paths. Use the same HTTPS origin as the test build’s base URL. Check both endpoints with `curl` before opening the test build.

```sh
curl --fail 'https://staging.example.net:8443/pcgeos/update/latest?channel=beta&language=DE&platform=pm32&versionTag=GEOS1'
curl --fail 'https://staging.example.net:8443/pcgeos-basebox/update/latest?channel=beta&versionTag=BBX1'
```

Repeat with `release`. Check the returned tags and download each returned URL. The server logs the requested `versionTag` and selects the fixture by channel. Omit `language` on one PC/GEOS request and confirm that it selects the English ZIP. Confirm that PC/GEOS returns `platform` in the response and archive URL. Basebox uses the fields `channel`, `versionTag`, `url`, and `hash`.

## 3. Run the tests on a disposable installation

1. Prepare a disposable Ensemble installation from the `GEOS1` and `BBX1` fixtures with the host launchers and configuration from the Ensemble package. Run setup for `GEOS1` and clear any host `BASEBOX_BUILD` override. Put the test build of `ensupd.geo` in the writable application tree so it remains available after the GEOS image changes. Register Ensemble Update directly in `execOnStartup`. Start Ensemble with the default release channel. Confirm that the server receives both requests and that no updater window appears. Launch Ensemble Update from GeoManager and ISDesk in separate runs. Confirm that the window opens immediately each time.
2. Check `release` and confirm that both tags match. Check `beta` and select PC/GEOS only. Confirm that the server logged `GEOS1` in the PC/GEOS request and `BBX1` in the Basebox request. Confirm that the updater replaces the packaged `SETUP.BAT` and sets `UPDATE.TXT`. After a full restart, confirm that `GFS.INI` points to `GEOS2`, Basebox still reports `BBX1`, and GSetup removed `UPDATE.TXT`. Check again and confirm that the PC/GEOS request now sends `GEOS2` and the Basebox request still sends `BBX1`.
3. Restore the disposable baseline. Repeat for Basebox only and then for both components. Check the active Basebox directory in the launcher log or DOS `BASEBOX_RELEASE_TAG`. Read `PATCHED.TXT` in the active version trees to verify which fixture is running. Switch back to `release` and confirm that the updater offers the older versions. Restart Ensemble with `release` still selected. Confirm that the updater opens only after it finds a selectable offer and that it installs nothing automatically.
4. Repeat with a corrupt copy of the `GEOS2` ZIP or stop the server during the download. Confirm that the updater reports the failure and leaves the previous startup scripts usable. For a wrong-language test, serve the DE ZIP in response to an EN request and confirm that the updater rejects it before replacing the startup files.
5. Check that the progress bar is hidden during an offer check. Start a combined update. With known download sizes, the bar must advance during each download and during extraction of GFS.IMG. It must continue from the midpoint for Basebox. With an unknown download size, check that the bar cycles within the current download phase. Verify that only successful marker publication fills the bar. After a failure, check that the bar disappears and the next attempt starts at zero.
