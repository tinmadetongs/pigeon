"""Exercise clip selectors and stored draft import against a local offline loader."""
from playwright.sync_api import sync_playwright
import http.server,threading,functools
class Handler(http.server.SimpleHTTPRequestHandler):
 def log_message(self,*a):pass
server=http.server.ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Handler,directory='web'))
threading.Thread(target=server.serve_forever,daemon=True).start()
with sync_playwright() as play:
 import shutil,os
 browser=play.chromium.launch(executable_path=os.environ.get("CROW_CHROMIUM") or shutil.which("chromium"),args=["--no-sandbox","--disable-gpu"])
 page=browser.new_page(service_workers="allow")
 page.set_default_timeout(16000)
 errors=[]
 page.on('pageerror',lambda e:errors.append(str(e)))
 page.route('**/*',lambda route: route.continue_() if route.request.url.startswith('http://127.0.0.1:') else route.abort())
 page.goto('http://127.0.0.1:%d/pigeon/'%server.server_port)
 try:
  page.wait_for_function("!document.querySelector('#file0').disabled")
  page.locator('#file0').set_input_files(['build/ko-fixtures/pad%d.wav'%i for i in range(4)])
  page.wait_for_function("document.querySelectorAll('#clips0 .clip-row').length===4")
  for i,r in enumerate([11025,16537,22050,33075]):
   page.locator('#clips0 .clip-row select').nth(i).select_option(str(r),force=True)
  print(page.locator('#estimate0').text_content())
  page.locator('#apply0').evaluate('e=>e.click()')
  page.wait_for_function("document.querySelector('#status').textContent.startsWith('Song 1 imported')")
  print(page.locator('#info0').text_content())
  assert page.locator('#info0').text_content().startswith('2.40 seconds')
  page.locator('#draft-stored0').evaluate('e=>e.click()')
  page.wait_for_function("document.querySelector('#status').textContent.startsWith('Stored song opened')")
  assert page.locator('#clips0 .clip-row select').evaluate_all('list=>list.map(e=>Number(e.value))')==[11025,16537,22050,33075]
  assert not errors,errors
  print("Browser import and stored reload passed")
 finally:
  print(page.locator('#status').text_content(),errors)
  browser.close()
server.shutdown()
