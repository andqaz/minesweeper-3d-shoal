/**
 * Проверка упакованного приложения на целевой ОС. Запускается ключом --shoal-smoke
 * в отдельном профиле и проверяет меню, графику, загрузку аудио и запуск партии.
 */
const { app } = require("electron");
const { writeFileSync } = require("node:fs");

/** Проверяет окно игры и записывает контрольный кадр в рабочий каталог. */
module.exports = async function checkWindow(win) {
  const contents = win.webContents;
  contents.on("console-message", (_event, details) =>
    console.log(details.message),
  );
  await contents.executeJavaScript(`(async()=>{
    const find=s=>document.querySelector(s);
    const delay=ms=>new Promise(ok=>setTimeout(ok,ms));
    for(let n=0;n<460&&!find('#locales button[lang="en"]');n++)await delay(200);
    console.log("SHOAL selecting language");find('#locales button[lang="en"]').click();
    if(find("#home").hidden||!find("canvas").getContext("webgl2"))throw Error("No menu or WebGL2");
    console.log("SHOAL testing music");const track=new Audio("M00.mp3");
    await new Promise((ok,fail)=>{track.onloadedmetadata=ok;track.onerror=()=>fail(Error("Audio load failed"));track.load()});
    find('#new').click();find('#field .active').click();
    console.log("SHOAL starting board");await delay(3000);
    if(find("dialog").open||!find("output").innerText.includes("10"))throw Error("Game did not start");
  })()`);
  const shot = await contents.capturePage();
  if (shot.isEmpty()) throw Error("Empty window");
  writeFileSync("shoal-test.png", shot.toPNG());
  console.log("SHOAL_SMOKE_OK");
  app.exit(0);
};
