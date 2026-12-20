/**
 * Р—Р°РїСѓСЃРє Р°РІС‚РѕРЅРѕРјРЅРѕР№ СЃР±РѕСЂРєРё SHOAL РґР»СЏ macOS Рё Linux.
 * РџСЂРѕС‚РѕРєРѕР» РѕС‚РєСЂС‹РІР°РµС‚ С‚РѕР»СЊРєРѕ С„Р°Р№Р»С‹ РєР°С‚Р°Р»РѕРіР° play РёР· РїРѕРґРїРёСЃС‹РІР°РµРјРѕР№ СЃР±РѕСЂРєРё.
 * РћС‚РґРµР»СЊРЅРѕРіРѕ HTTP-СЃРµСЂРІРµСЂР° Рё РґРѕСЃС‚СѓРїР° РёР· СЃС‚СЂР°РЅРёС†С‹ Рє Node.js РЅРµС‚.
 */
const {
  app,
  BrowserWindow,
  protocol,
  net,
  Menu,
  session,
} = require("electron");
const path = require("node:path");
const { pathToFileURL } = require("node:url");

protocol.registerSchemesAsPrivileged([
  {
    scheme: "shoal",
    privileges: {
      standard: true,
      secure: true,
      supportFetchAPI: true,
      stream: true,
      corsEnabled: true,
    },
  },
]);
const smoke = process.argv.includes("--shoal-smoke");
if (smoke) {
  app.setPath(
    "userData",
    require("node:fs").mkdtempSync(
      path.join(app.getPath("temp"), "shoal-test-"),
    ),
  );
  if (process.platform === "linux") {
    app.commandLine.appendSwitch("enable-unsafe-swiftshader");
    app.commandLine.appendSwitch("use-angle", "swiftshader");
  }
  setTimeout(() => app.exit(2), 60000).unref();
}

async function start() {
  const root = path.join(app.getAppPath(), "play");
  protocol.handle("shoal", (request) => {
    const { hostname, pathname } = new URL(request.url);
    if (hostname !== "game" || !/^\/[\w.-]+\.[a-z0-9]+$/i.test(pathname))
      return new Response(null, { status: 404 });
    const file = pathToFileURL(path.join(root, pathname.slice(1)));
    return net.fetch(file.href, { headers: request.headers });
  });
  session.defaultSession.setPermissionRequestHandler(
    (_contents, _permission, callback) => callback(false),
  );
  Menu.setApplicationMenu(null);
  const win = new BrowserWindow({
    width: 1280,
    height: 800,
    minWidth: 680,
    minHeight: 540,
    icon: path.join(root, "shoal.png"),
    backgroundColor: "#071f29",
    webPreferences: {
      sandbox: true,
      nodeIntegration: false,
      contextIsolation: true,
    },
  });
  win.webContents.setWindowOpenHandler(() => ({ action: "deny" }));
  win.webContents.on("will-navigate", (event, url) => {
    event.preventDefault();
    if (url === "shoal://game/quit") win.close();
  });
  win.webContents.on("before-input-event", (event, input) => {
    if (
      input.type === "keyDown" &&
      input.key === "F11" &&
      !input.isAutoRepeat
    ) {
      event.preventDefault();
      win.setFullScreen(!win.isFullScreen());
    }
  });
  if (smoke)
    win.webContents.on("console-message", (_event, details) =>
      console.log(details.message),
    );
  await win.loadURL("shoal://game/index.html");
  if (smoke) await require("./smoke.cjs")(win);
}
app
  .whenReady()
  .then(start)
  .catch((error) => {
    console.error(error);
    app.exit(1);
  });
app.on("window-all-closed", () => app.quit());
