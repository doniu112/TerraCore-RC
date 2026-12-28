from playwright.sync_api import sync_playwright
from pathlib import Path
with sync_playwright() as pw:
 b=pw.chromium.launch(args=['--no-sandbox'])
 p=b.new_page(locale='pl-PL',viewport={'width':360,'height':760});p.on('pageerror',lambda e: print('ERROR',e));p.on('dialog',lambda d:d.accept())
 p.goto(Path('app/src/main/assets/index.html').resolve().as_uri())
 for code,title,horn in [('en','Connect your model','Horn'),('de','Modell verbinden','Hupe'),('pl','Połącz swój model','Klakson')]:
  p.select_option('#language',code)
  p.reload()
  assert p.inner_text('h1')==title and p.locator('html').get_attribute('lang')==code
  p.click('#test')
  for i in range(1,6):
   p.click(f'nav button:nth-child({i})')
   if i in (2,3):p.locator('summary').last.click()
   assert p.evaluate("!changed() && document.body.scrollWidth<=360")
  assert horn in p.inner_text('#light10')
  p.click('#light10')
  p.reload()
 p.click('#test');p.click('nav button:nth-child(2)');assert p.locator('details').count()==20
 p.locator('summary').first.click();p.locator('details input').first.fill('Test')
 assert p.evaluate("changed() && validate(cfg).profiles[0].channels[0].name==='Test'")
 assert p.evaluate("document.body.scrollWidth<=360")
 p.click('nav button:nth-child(3)');assert p.locator('details').count()==8
 p.click('nav button:nth-child(4)');assert p.locator('#apply').count()==0
 p.evaluate("""()=>{launch();window.mock=copy(demoConfig);window.dirty=false;window.armed=false;window.Receiver={call(n,k,p){let r;if(k==='read')r=mock;if(k==='state')r={connected:true,fresh:true,active:mock.active,armed:armed,pending:false,saving:false,fault:false,dirty:dirty,pulses:Array(20).fill(1500),inputs:Array(19).fill(0)};if(k==='apply'){mock=JSON.parse(p);dirty=true;r={queued:true}}if(k==='save'){dirty=false;r={saved:true}}reply(n,true,JSON.stringify(r))}}}""")
 p.click('#link');p.locator('select').first.select_option('1');p.click('nav button:nth-child(4)');p.click('#apply',timeout=3000);p.wait_for_timeout(500);assert p.evaluate('dirty && !busy');p.click('#save',timeout=3000);p.wait_for_timeout(500);assert p.evaluate('!dirty && !busy');assert p.evaluate('mock.active===1');print(p.inner_text('#msg'))
 p.evaluate('armed=true');p.wait_for_timeout(1000);assert p.evaluate('live.armed');assert p.is_disabled('#save') and p.is_disabled('#apply')
 print('Mobile demo, profiles, channels, mixes, mock apply/save, armed guard OK')
 p.evaluate("launch()");p.click('#test');p.click('nav button:last-child');p.click('#light0');p.click('#light11');assert p.evaluate('dm===2048')
 p.click('#light1');assert p.evaluate('dm===2')
 p.click('#light10');p.wait_for_timeout(500);assert p.evaluate('dm===2');p.click('#clearLights');assert p.evaluate('dm===0')
 p.get_by_text('Zmień układ').click();p.click('#light0');p.click('#light1');p.get_by_text('Gotowe').click();assert p.evaluate('order[0]===1')
 assert p.evaluate("document.body.scrollWidth<=360")
 p.evaluate("""()=>{launch();window.mock=copy(demoConfig);window.dirty=false;window.armed=false;window.mask=0;window.rev=0;window.Receiver={call(n,k,p){let r;if(k==='read')r=mock;if(k==='state')r={connected:true,fresh:true,active:mock.active,armed:armed,pending:false,saving:false,fault:false,dirty:dirty,pulses:Array(20).fill(1500),inputs:Array(19).fill(0),session:armed?111:0,panel:2,revision:rev,lights:mask,available:4095};if(k==='apply'){mock=JSON.parse(p);dirty=true;r={queued:true}}if(k==='save'){dirty=false;r={saved:true}}if(k==='light'){let x=JSON.parse(p);if(x.session===111&&x.revision===rev){rev++;mask=1<<x.key;r={ok:true}}}reply(n,true,JSON.stringify(r))}}}""")
 p.click('#link');p.click('nav button:last-child');p.click('#setupPilot');assert p.evaluate('validate(cfg).profiles[0].channels.filter(c=>c.mode===7).length===11')
 p.click('nav button:nth-child(4)');p.click('#apply',timeout=2000);p.wait_for_timeout(500);p.click('#save',timeout=2000);p.wait_for_timeout(500)
 p.click('nav button:last-child');assert p.is_disabled('#light2');p.evaluate('armed=true');p.click('#light2',timeout=2500);assert p.evaluate('live.lights===4')
 print('Pilot live and demo OK')
