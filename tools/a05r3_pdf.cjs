const fs = require('fs'), path = require('path');
const {chromium} = require('../.venv/cad/node_modules/playwright-core');
const dir = path.resolve(process.argv[2]);
(async () => {
  const browser = await chromium.launch({executablePath: process.env.CHROME_PATH || 'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true});
  try {
    const page = await browser.newPage();
    await page.emulateMedia({media:'print'});
    for (const stem of ['order','trial_order']) {
      const source = fs.readFileSync(path.join(dir,stem+'.html'),'utf8');
      await page.setContent(source.replace(/angle[01]\.png/g, name=>
        'data:image/png;base64,'+fs.readFileSync(path.join(path.dirname(dir),name)).toString('base64')));
      const status = await page.evaluate(async () => {
        await document.fonts.ready;
        await Promise.all(Array.from(document.images,i=>i.decode()));
        const main=document.querySelector('main');
        return {height:main.scrollHeight, available:main.clientHeight,remaining:main.querySelector('footer').getBoundingClientRect().top-main.querySelector('aside').getBoundingClientRect().bottom};
      });
      console.log(stem,status);
      if(status.height>status.available+1 || status.remaining<6) throw Error('Insufficient space on page');
      await page.pdf({path:path.join(dir,stem+'.pdf'),printBackground:true,preferCSSPageSize:true});
    }
  } finally { await browser.close(); }
})().catch(e=>{console.error(e);process.exitCode=1});
