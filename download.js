/* Подбор файла для главной кнопки SHOAL по локальным данным браузера.
 * Источник ссылок — раздел требований. При неопределённой платформе
 * оставляем переход к ручному выбору, ничего не загружаем без клика.
 */

/** Возвращает ключ доступной сборки или null для ручного выбора. */
export async function detectBuild(browser) {
  const hints = browser.userAgentData;
  const ua = browser.userAgent || "";
  if (hints?.mobile || /Android|CrOS|iPhone|iPad|Windows Phone/i.test(ua))
    return null;
  const os = hints?.platform || browser.platform || ua;
  const windows = /^(Win32|Win64|Windows)|Windows NT/i.test(os);
  // Store сам выбирает подходящий пакет x64 или ARM64 даже без Client Hints.
  if (windows) return "winStore";
  if (!/Linux/i.test(os)) return null;

  let arch, bits;
  try {
    const cpu = await hints?.getHighEntropyValues?.([
      "architecture",
      "bitness",
    ]);
    arch = cpu?.architecture?.toLowerCase();
    bits = cpu?.bitness;
  } catch {
    // Браузер может запрещать подробные сведения о процессоре.
  }
  const legacy = ua + " " + (browser.platform || "");
  if (bits === "32") return null;
  if (arch && !["x86", "x86_64", "x64"].includes(arch)) return null;
  if (!arch && /aarch64|arm64/i.test(legacy)) return null;
  if (!bits && !/x86_64|amd64|x64|Win64|WOW64/i.test(legacy)) return null;
  return /Ubuntu|Debian|Linux Mint/i.test(ua) ? "deb" : "linux";
}

/** Привязывает выбранный пакет к кнопке и показывает ОС и архитектуру. */
export async function configureDownload() {
  const build = await detectBuild(window.navigator);
  if (!build) return;
  const file = document.querySelector(
    '.downloads [data-build="' + build + '"]',
  );
  if (!file) return;
  const button = document.querySelector("#download");
  button.href = file.href;
  button.querySelector("small").textContent = file.dataset.platform;
}
