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
            language = query.get('language', ['EN'])[0].upper()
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
with ThreadingHTTPServer(('127.0.0.1', 8443), handler) as server:
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(cert_file, key_file)
    server.socket = context.wrap_socket(server.socket, server_side=True)
    server.serve_forever()
