const FULL = { maxWidth: "infinity", maxHeight: "infinity" };
const P = (light, dark) => ({ light, dark });
const INK = "#FFFFFF", SOFT = "#FFFFFFD9", SUN = "#FFD15C";
const LOOKS = { clearDay: [P("#2A69B0", "#173F6E"), P("#1D4E87", "#0F2C4F")], cloudyDay: [P("#46688F", "#2A425F"), P("#314C6C", "#1B2D43")], rain: [P("#3A5674", "#22364C"), P("#273D55", "#152434")], snow: [P("#4F6F96", "#2C4360"), P("#38526F", "#1C2E44")], night: [P("#232F58", "#1A2344"), P("#171F3D", "#10172F")] };

// ---- Dobby: pictures of the same 3D model that walks over the desktop ----
const HOME = "https://raw.githubusercontent.com/tamerpusat/Dobby/v1.0.0/widget/resimler/";
const WORN = { hot: "sade", mild: "haki", cool: "cizgili", cold: "orgu", rain: "kazak" };   // only what Dobby really wore; the warmest one was knitted for him by hand
const POSES = { otur: { w: 416, h: 592, base: 23 }, uyku: { w: 576, h: 320, base: 42 } };   // pixels of the picture, 460 to a unit; base: from its lower edge to the ground
const dobby = (outfit, asleep, unit, mid, ground, label) => {   // unit: points for 1 unit of the model, mid: his middle, ground: where he sits
  const p = POSES[asleep ? "uyku" : "otur"], k = unit / 460;
  return Image(HOME + (asleep ? "uyku-" : "otur-") + WORN[outfit] + ".png", { mode: "fill", media: true, label, width: p.w * k, height: p.h * k, offset: { x: mid - p.w * k / 2, y: ground - (p.h - p.base) * k } });
};

// ---- weather ----
const line = (color, lineWidth = 2) => ({ stroke: color, lineWidth, lineCap: "round" });
const draw = (d, w, h, paint) => Path({ d, width: w, height: h, ...paint });
const onGrid = s => s.match(/[A-Z][^A-Z]*/g).map(c => [c[0], ...(c.slice(1).match(/[\d.]+/g) || []).map(v => v / 20)]);
const SKY_GLYPHS = { low: "M5 17.4C3.3 17.4 2 16.1 2 14.4C2 12.9 3.1 11.6 4.6 11.4C5.3 9.6 7 8.4 9 8.4C11.4 8.4 13.3 10.1 13.7 12.4C14.9 12.7 15.8 13.7 15.8 14.9C15.8 16.3 14.7 17.4 13.3 17.4Z", mid: "M5.6 15.6C3.7 15.6 2.2 14.1 2.2 12.2C2.2 10.5 3.5 9 5.2 8.8C6 6.4 7.9 4.6 10.2 4.6C12.9 4.6 15.1 6.8 15.5 9.6C16.9 9.9 17.8 11.2 17.8 12.6C17.8 14.3 16.6 15.6 15 15.6Z", high: "M5.6 12.4C3.7 12.4 2.2 10.9 2.2 9C2.2 7.3 3.5 5.8 5.2 5.6C6 3.6 7.9 2.2 10.2 2.2C12.9 2.2 15.1 4.2 15.5 6.8C16.9 7.1 17.8 8.2 17.8 9.6C17.8 11.2 16.6 12.4 15 12.4Z",
  sun: "M9.4 6.8C9.9 5.2 11.4 4.2 13 4.2C15.1 4.2 16.8 5.9 16.8 8C16.8 9.1 16.3 10.1 15.6 10.8C15.3 10.7 15.1 10.6 14.9 10.6C14 8.4 11.9 6.9 9.4 6.8Z", rays: "M13 1L13 2.2M17.9 3.1L17.1 3.9M20 8L18.8 8M8.1 3.1L8.9 3.9", moon: "M10.4 6.9C10.5 4.6 11.9 2.7 13.9 2C13.5 4.9 15.6 7.6 18.6 7.7C18.1 9.3 16.9 10.5 15.4 11C15.2 10.9 15.1 10.8 14.9 10.7C14.1 8.7 12.4 7.3 10.4 6.9Z",
  rain: "M6.4 14.6L5.4 17.8M10.4 14.6L9.4 17.8M14.4 14.6L13.4 17.8", drizzle: "M6 14.8L5.7 15.8M10 16.6L9.7 17.6M14 14.8L13.7 15.8", snow: "M6 15.2L6 15.3M10 15.2L10 15.3M14 15.2L14 15.3M8 17.8L8 17.9M12 17.8L12 17.9", fog: "M4 14.9L14 14.9M6 17.6L16 17.6", storm: "M10.8 13.2L7.6 16.6L9.8 16.6L9 19.4L12.6 15.6L10.2 15.6Z" };
const skyGlyph = (kind, font, cloud, sun, wet, night, label) => { const s = font * 1.2, fill = (k, c) => draw(onGrid(SKY_GLYPHS[k]), s, s, { fill: c }), rule = (k, c, w = 13) => draw(onGrid(SKY_GLYPHS[k]), s, s, line(c, s / w));
  return kind === "clear" ? Icon(night ? "moon" : "sun", { style: "fill", font, color: sun, label }) : ZStack({ width: s, height: s, label }, kind === "partly" ? [fill("low", cloud), fill(night ? "moon" : "sun", sun), night ? null : rule("rays", sun, 16)] : kind === "cloud" ? fill("mid", cloud) : [fill("high", cloud), kind === "storm" ? fill(kind, sun) : rule(kind, kind === "rain" || kind === "drizzle" ? wet : cloud, kind === "snow" ? 11 : 13)]); };
const wetCode = c => (c >= 51 && c <= 67) || (c >= 80 && c <= 82) || c >= 95, snowCode = c => (c >= 71 && c <= 77) || c === 85 || c === 86;
const word = c => (c === 0 ? "Açık" : c <= 2 ? "Az bulutlu" : c === 3 ? "Bulutlu" : c <= 48 ? "Sisli" : c <= 57 ? "Çiseliyor" : c <= 67 ? "Yağmurlu" : c <= 77 ? "Karlı" : c <= 82 ? "Sağanak" : c <= 86 ? "Karlı" : "Fırtınalı");
const skyOf = (c, day, size = 17) => skyGlyph(c === 0 ? "clear" : c <= 2 ? "partly" : c === 3 ? "cloud" : c <= 48 ? "fog" : c <= 57 ? "drizzle" : snowCode(c) ? "snow" : c >= 95 ? "storm" : "rain", size, INK, SUN, "#9AD8FF", !day, word(c));
const kindOf = (c, day) => (wetCode(c) ? "rain" : snowCode(c) ? "snow" : !day ? "night" : c >= 3 ? "cloudyDay" : "clearDay");
const outfitOf = (c, celsius) => (wetCode(c) ? "rain" : snowCode(c) || celsius < 10 ? "cold" : celsius < 18 ? "cool" : celsius >= 25 ? "hot" : "mild");
const adviceOf = (c, celsius, soon, day) => c >= 95 ? "Fırtına var, içeride kal." : wetCode(c) ? "Şemsiyeni al, kazağını giy." : snowCode(c) ? "Kar var, sıkı giyin." : soon ? "Yağmur geliyor, şemsiye al." : celsius < 5 ? "Çok soğuk, kat kat giyin." : celsius < 18 ? "Hava serin, hırkanı giy." : celsius < 25 ? "Hava güzel, ince giyin." : !day ? "Sıcak gece, su iç." : celsius >= 32 ? "Çok sıcak, gölgede kal." : "Hava sıcak, bol su iç.";
const deg = v => Math.round(v) + "°";

const read = ctx => {   // what holds at ctx.now: between 2 loads the hour that has begun stands for "now"
  const w = ctx.state.w; if (!w) return null;
  const at = w.hours.filter(h => h.at <= ctx.now).pop() ?? w.hours[0], fresh = ctx.now - w.got < 3600000, code = fresh ? w.code : at.code, temp = fresh ? w.temp : at.temp, day = at.day, next = w.hours.filter(h => h.at > ctx.now).slice(0, 6);
  const celsius = w.unit === "F" ? (temp - 32) / 1.8 : temp, today = w.days.filter(d => d.at <= ctx.now).pop() ?? w.days[0];
  return { w, code, temp, day, next, today, outfit: outfitOf(code, celsius), advice: adviceOf(code, celsius, next.slice(0, 4).some(h => wetCode(h.code)), day), shown: Math.round(temp) + "°" + w.unit };
};

widget = {
  layout: 2,
  initialState: { w: null, place: "", err: "" },
  refreshMinutes: 30,
  async load(ctx) {
    let here;
    try { here = await location.current({ maxAge: 600, place: true }); } catch (e) { if (!ctx.state.w) throw e; ctx.state.w = null; ctx.state.place = ""; ctx.state.err = "location"; return; }
    const r = await fetch("https://api.open-meteo.com/v1/forecast?latitude=" + here.latitude.toFixed(2) + "&longitude=" + here.longitude.toFixed(2)
      + "&current=temperature_2m,weather_code,is_day&hourly=temperature_2m,weather_code,is_day&daily=temperature_2m_max,temperature_2m_min,weather_code"
      + "&forecast_days=7&timezone=auto&timeformat=unixtime&temperature_unit=" + ctx.units.temperature);
    if (!r.ok) throw new Error("HTTP " + r.status + " for forecast: " + (await r.text()).slice(0, 200));
    const d = await r.json();
    ctx.state.w = { zone: d.timezone, unit: ctx.units.temperature === "fahrenheit" ? "F" : "C", got: ctx.now, temp: d.current.temperature_2m, code: d.current.weather_code,
      hours: d.hourly.time.map((t, i) => ({ at: t * 1000, temp: d.hourly.temperature_2m[i], code: d.hourly.weather_code[i], day: d.hourly.is_day[i] === 1 })).slice(0, 72),
      days: d.daily.time.map((t, i) => ({ at: t * 1000, hi: d.daily.temperature_2m_max[i], lo: d.daily.temperature_2m_min[i], code: d.daily.weather_code[i] })) };
    ctx.state.place = here.place?.city ?? here.place?.name ?? ""; ctx.state.err = "";
  },
  actions: { async refresh(ctx) { await widget.load(ctx); } },
  leftOut: { small: ["refresh"] },
  timeline(ctx) { const next = Math.ceil((ctx.now + 1000) / 3600000) * 3600000; return Array.from({ length: 3 }, (_, i) => ({ at: next + i * 3600000, state: {} })); },
  render(ctx) {
    const f = ctx.family, W = ctx.width, H = ctx.height, n = read(ctx), wide = f === "extraWide", LEFT = { maxWidth: "infinity", frameAlign: "leading" };
    const [ground, ledge] = LOOKS[n ? kindOf(n.code, n.day) : "clearDay"];
    const t = (s, font, weight = "regular", o = {}) => Text(String(s), { font, weight, color: INK, lineLimit: 1, ...o });
    const failed = ctx.loadError || ctx.state.err, big = f === "large" || f === "extraLarge" || wide;
    const L = f === "small" ? 98 : f === "medium" ? 114 : 200, colW = wide ? 366 : W, mid = f === "small" ? 120 : f === "medium" ? 226 : colW - 114;
    const outfit = n ? n.outfit : "mild", hourNow = Number(new Intl.DateTimeFormat("en-GB", { hour: "2-digit", hourCycle: "h23", timeZone: n?.w.zone ?? ctx.timeZone }).format(new Date(ctx.now))), asleep = hourNow >= 23 || hourNow < 7;   // at night he sleeps
    const clothes = asleep ? { hot: "Dobby uyuyor", rain: "Dobby renkli kazağıyla uyuyor", cold: "Dobby el örgüsü kazağıyla uyuyor", cool: "Dobby çizgili yeleğiyle uyuyor", mild: "Dobby haki yeleğiyle uyuyor" }[outfit] : { hot: "Dobby", rain: "Dobby, renkli kazağıyla", cold: "Dobby, el örgüsü kazağıyla", cool: "Dobby, çizgili yeleğiyle", mild: "Dobby, haki yeleğiyle" }[outfit];
    const unit = asleep ? (f === "small" ? 60 : f === "medium" ? 98 : 142) : f === "small" ? 73 : f === "medium" ? 86 : 150, middle = asleep ? (f === "small" ? W - 37 : f === "medium" ? 226 : colW - 112) : mid;
    const scene = (...kids) => ZStack({ align: "topLeading", containerBackground: { linear: [ground, ground] }, tint: SUN, color: INK, design: "rounded", lineGap: 3, fullBleed: true, padding: 0, ...FULL, frameAlign: "topLeading" },
      Ellipse({ fill: { radial: ["#FFFFFF2E", "#FFFFFF12", "#FFFFFF00"], radius: L * 0.55 }, width: L * 1.1, height: L * 1.1, offset: { x: mid - L * 0.55, y: L * 0.02 } }),
      Rectangle({ fill: ledge, width: W, height: H - L, offset: { x: 0, y: L } }), wide ? Rectangle({ fill: ledge, width: W - 378, height: H, offset: { x: 378, y: 0 } }) : null,
      Ellipse({ fill: "#00000059", width: unit * (asleep ? 1.0 : 0.62), height: 7, blur: 3, offset: { x: middle - unit * (asleep ? 0.5 : 0.31), y: L + 1 } }), dobby(outfit, asleep, unit, middle, L + (asleep ? 1 : 5), clothes), ...kids);
    const at = (x, y, w, h, node) => ZStack({ align: "topLeading", width: w, height: h, frameAlign: "topLeading", offset: { x, y } }, node);
    const place = n ? ctx.state.place || "Burada" : "Dobby", hero = n ? n.shown : "–°", tip = n ? n.advice : failed ? "Hava bilgisini bekliyorum." : "Havaya bakıyorum.";
    const sky = n ? word(n.code) : "Hava", temp = (font, w) => t(hero, font, "bold", { width: w, frameAlign: "leading", minScale: 0.6, contentTransition: "numericText", accentable: true });
    const again = Button({ action: "refresh" }, Icon("arrow-clockwise", { label: "Yenile", font: 17, color: SOFT, width: 32, height: 32, frameAlign: "topTrailing" }));
    if (f === "small") return scene(at(20, 20, 68, 74, VStack({ align: "leading", spacing: 2 }, t(place.length > 8 ? "Burada" : place, 13, "regular", { width: 64, frameAlign: "leading", minScale: 0.8, color: SOFT }), temp(28, 57), t(sky, 13, "semibold", { width: 68, frameAlign: "leading", minScale: 0.8 }))),
      at(20, 106, W - 40, 38, Text(tip, { font: 13, weight: "semibold", color: INK, lineLimit: 2, width: W - 40, frameAlign: "leading" })));
    const range = n ? "En çok " + deg(n.today.hi) + ", az " + deg(n.today.lo) : "";
    const say = (y, w, font) => at(20, y, w, 24, HStack({ spacing: 6, width: w, height: 24, frameAlign: "leading" }, t("Dobby:", font, "bold", { color: SUN, fixedSize: true }), t(tip, font, "semibold", { ...LEFT, minScale: 0.8 })));
    if (f === "medium") return scene(at(20, 18, 136, 92, VStack({ align: "leading", spacing: 2 }, t(place, 15, "regular", { width: 136, frameAlign: "leading", color: SOFT, minScale: 0.8 }), temp(28, 120), t(sky, 15, "semibold"), t(range, 13, "regular", { width: 136, frameAlign: "leading", color: SOFT, margin: { top: 4 } }))),
      at(W - 52, 20, 32, 32, again), say(122, W - 40, 15));
    const is12 = ctx.units.hours === 12, hour = ms => new Intl.DateTimeFormat(is12 ? "en-US" : "en-GB", { ...(is12 ? { hour: "numeric", hour12: true } : { hour: "2-digit", minute: "2-digit", hourCycle: "h23" }), timeZone: n.w.zone ?? ctx.timeZone }).format(new Date(ms)).replace(" ", "");
    const strip = w => n ? HStack({ spacing: 0, width: w }, n.next.map((h, i) => [i ? Spacer({ minLength: 0 }) : null, VStack({ spacing: 6, width: 40 }, t(hour(h.at), 13, "regular", { color: SOFT, fixedSize: true }), ZStack({ height: 26 }, skyOf(h.code, h.day, 20)), t(deg(h.temp), 15, "semibold", { fixedSize: true, monospacedDigit: true }))])) : t("Saatlik tahmin birazdan burada.", 15, "regular", { color: SOFT });
    const words = at(20, 20, 124, 168, VStack({ align: "leading", spacing: 7 }, t(place, 15, "regular", { width: 124, frameAlign: "leading", color: SOFT, minScale: 0.8 }), temp(48, 124), t(sky, 17, "semibold"), n ? t("En çok " + deg(n.today.hi), 15, "regular", { color: SOFT }) : null, n ? t("En az " + deg(n.today.lo), 15, "regular", { color: SOFT }) : null));
    const base = [words, at(W - 52, 20, 32, 32, again), say(222, colW - 40, 17), at(20, 262, colW - 40, 78, strip(colW - 40))];
    if (f === "large") return scene(...base);
    const days = n ? n.w.days.filter(d => d.at >= n.today.at) : [], rows = Math.min(days.length, wide ? 7 : 5), rh = wide ? 38 : 34, dw = wide ? W - 20 - 398 : W - 40;
    const low = Math.min(...days.map(d => d.lo)), high = Math.max(...days.map(d => d.hi)), bw = dw - 60 - 26 - 40 - 40 - 32, px = v => bw * (v - low) / Math.max(1, high - low);
    const row = (d, i) => HStack({ spacing: 8, height: rh, width: dw }, t(i === 0 ? "Bugün" : new Intl.DateTimeFormat("tr-TR", { weekday: "short", timeZone: n.w.zone ?? ctx.timeZone }).format(new Date(d.at + 43200000)), 15, "semibold", { width: 60, frameAlign: "leading" }), ZStack({ width: 26 }, skyOf(d.code, true)),
      t(deg(d.lo), 15, "regular", { width: 40, frameAlign: "trailing", color: SOFT, monospacedDigit: true }), ZStack({ align: "leading", width: bw, height: 8 }, Capsule({ fill: "#FFFFFF2E", width: bw, height: 8 }), Capsule({ fill: SUN, width: Math.max(8, px(d.hi) - px(d.lo)), height: 8, offset: { x: px(d.lo) } })), t(deg(d.hi), 15, "semibold", { width: 40, frameAlign: "trailing", monospacedDigit: true }));
    const list = n ? VStack({ spacing: 0, width: dw }, days.slice(0, rows).map(row)) : t("Günler birazdan burada.", 15, "regular", { color: SOFT });
    if (wide) return scene(...base.filter((_, i) => i !== 1), at(W - 52, 20, 32, 32, again), at(398, 20, dw - 40, 24, t("Bu hafta", 17, "semibold")), at(398, 62, dw, H - 82, list));
    return scene(...base, at(20, 362, dw, H - 382, list));
  },
  extraWide: ctx => widget.render(ctx),
  lockScreen: {
    circular: ctx => { const n = read(ctx); return VStack({ spacing: 0 }, Icon(n ? { hot: "sun", rain: "umbrella", cold: "snowflake", cool: "wind", mild: "cloud-sun" }[n.outfit] : "cloud", { font: 17, style: "fill", label: n ? word(n.code) : "Hava" }), Text(n ? deg(n.temp) : "–", { font: 17, weight: "semibold", lineLimit: 1, minScale: 0.6 })); },
    rectangular: ctx => { const n = read(ctx); return VStack({ align: "leading", spacing: 0, maxWidth: "infinity", frameAlign: "leading" }, Text(n ? n.shown + " " + word(n.code) : "Dobby", { font: 15, weight: "semibold", lineLimit: 1 }), Text(n ? n.advice : "Havaya bakıyorum.", { font: 15, lineLimit: 2, minScale: 0.8 })); },
    inline: ctx => { const n = read(ctx); return Text(n ? n.shown + " " + word(n.code) : "Dobby: hava"); },
  },
};
