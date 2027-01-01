"""Serve the Arctic Web build only on this computer."""
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
import os, sys, webbrowser

class GameFiles(SimpleHTTPRequestHandler):
    extensions_map = {**SimpleHTTPRequestHandler.extensions_map,
                      '.wasm': 'application/wasm', '.js': 'text/javascript'}
    def end_headers(self):
        self.send_header('Cross-Origin-Opener-Policy','same-origin')
        self.send_header('Cross-Origin-Embedder-Policy','require-corp')
        self.send_header('Cache-Control','no-cache')
        super().end_headers()

    def send_head(self):
        if self.path.split('?')[0] not in ('/', '/index.html', '/game.js', '/game.wasm', '/game.data'):
            self.send_error(404)
            return
        return super().send_head()

if __name__ == '__main__':
    os.chdir(Path(__file__).resolve().parent)
    try:
        server=ThreadingHTTPServer(('127.0.0.1', 18151), GameFiles)
    except OSError as error:
        sys.exit('Порт 18151 недоступен. Закройте предыдущую копию игры. '+str(error))
    with server:
        url='http://127.0.0.1:18151/'
        print(url, 'Для остановки нажмите Ctrl+C.',flush=True)
        if '--no-browser' not in sys.argv:
            webbrowser.open(url)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
