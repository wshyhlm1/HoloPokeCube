const fs = require("fs");
const moduleBytes = fs.readFileSync(".venv/preview.wasm");
const env = {
  sinf: Math.sin,
  cosf: Math.cos,
  sqrtf: Math.sqrt,
  roundf: Math.round,
  fabsf: Math.abs,
  fmodf: (a, b) => a % b,
};
const { render, memory } = new WebAssembly.Instance(
  new WebAssembly.Module(moduleBytes),
  { env }
).exports;

// 1. 生成 7 只宝可梦连播演示 raw 流（每只 3.0 秒 @ 15fps = 45 帧，演示大招/互动/变身！）
const out = fs.openSync(".venv/scenes.raw", "w");
const fps = 15;
const perScene = 45;

for (let scene = 0; scene < 7; scene++) {
  for (let i = 0; i < perScene; i++) {
    const s = i / fps; // 0..3.0s
    const tilt = 0.65 * Math.sin(s * 2.1);
    const lift = 0.25 * Math.cos(s * 2.6);
    const sound = 0.78 * Math.pow(0.5 + 0.5 * Math.cos(s * 10.5), 4);
    const beat = sound > 0.5 ? sound : 0;
    const gust = Math.max(0, 1 - Math.abs(s - 1.5) * 2.4);
    const waterTilt = scene === 3 && s > 1.8 ? 0.55 : tilt;

    let skill = 0, feed = 0, bonk = 0, slowAlert = 0, shellder = 0, headache = 0, gengarHide = 0, subForm = 0;
    const transition = i < 4 ? (1 - i / 4) : 0;

    if (scene === 0) { // 皮卡丘：前段投喂番茄酱，后段十万伏特！
      if (s > 0.6 && s < 1.5) feed = 1 - (s - 0.6) / 0.9;
      if (s > 1.9) skill = 1 - (s - 1.9) / 1.1;
    } else if (scene === 1) { // 呆呆兽：大舌贝咬尾巴 + 问号
      if (s > 0.7 && s < 2.2) shellder = 1;
      if (s > 2.2) slowAlert = 1;
    } else if (scene === 2) { // 百变怪：本体 -> 豆豆眼皮卡丘 -> 豆豆眼精灵球！
      if (s < 1.0) subForm = 0;
      else if (s < 2.0) { subForm = 1; if (s < 1.35) skill = 1 - (s - 1.0) / 0.35; }
      else { subForm = 7; if (s < 2.35) skill = 1 - (s - 2.0) / 0.35; }
    } else if (scene === 3) { // 拉普拉斯：倾斜海面 -> 绝对零度结冰！
      if (s > 1.8) skill = 1 - (s - 1.8) / 1.2;
    } else if (scene === 4) { // 可达鸭：头痛蓄力 -> 浮空精神强念！
      headache = Math.min(1, s / 1.5);
      if (s > 1.5) skill = 1 - (s - 1.5) / 1.5;
    } else if (scene === 5) { // 恶作剧耿鬼：捉迷藏 -> 影子球！
      if (s > 0.7 && s < 1.6) gengarHide = 1 - (s - 0.7) / 0.9;
      if (s > 1.8) skill = 1 - (s - 1.8) / 1.2;
    } else if (scene === 6) { // 伊布：原版 -> 抽中月亮伊布 -> 仙子伊布！
      if (s < 1.0) subForm = 0;
      else if (s < 2.0) { subForm = 4; if (s < 1.4) skill = 1 - (s - 1.0) / 0.4; }
      else { subForm = 5; if (s < 2.4) skill = 1 - (s - 2.0) / 0.4; }
    }

    const addr = render(
      scene, s, tilt, lift, sound, beat, gust, waterTilt,
      skill, feed, bonk, slowAlert, shellder, headache, gengarHide,
      transition, subForm, 0, 0
    );
    fs.writeSync(out, new Uint8Array(memory.buffer, addr, 240 * 240 * 2));
  }
}
fs.closeSync(out);

// 2. 同时导出一组 8 格高清关键帧（7只主角 + 豆豆眼百变怪皮卡丘/月亮伊布）用于一眼总览拼图！
const gridOut = fs.openSync(".venv/pokemon_grid.raw", "w");
const shots = [
  // [scene, s, tilt, sound, beat, gust, waterTilt, skill, feed, bonk, slowAlert, shellder, headache, gengarHide, subForm, dittoDisguise, sleeping]
  [0, 2.2,  0.35, 0.7, 0.7, 0.0, 0.0, 0.75, 0.6, 0, 0, 0, 0,   0, 0, 0, 0], // 皮卡丘十万伏特+番茄酱
  [1, 1.4, -0.20, 0.2, 0.0, 0.0, 0.0, 0.00, 0.0, 0, 1, 1, 0,   0, 0, 0, 0], // 呆呆兽+大舌贝+大问号
  [2, 0.6,  0.25, 0.8, 0.8, 0.2, 0.0, 0.00, 0.0, 0, 0, 0, 0,   0, 0, 0, 0], // 百变怪软萌果冻+音浪
  [2, 1.5, -0.20, 0.5, 0.5, 0.0, 0.0, 0.00, 0.0, 0, 0, 0, 0,   0, 1, 0, 0], // 百变怪豆豆眼皮卡丘!
  [3, 1.2,  0.55, 0.6, 0.3, 0.6, 0.55,0.00, 0.0, 0, 0, 0, 0,   0, 0, 0, 0], // 拉普拉斯倾斜海面+雪花音符
  [4, 2.0,  0.30, 0.4, 0.2, 0.0, 0.0, 0.80, 0.0, 0, 0, 0, 1.0, 0, 0, 0, 0], // 可达鸭浮空精神强念!
  [5, 2.1,  0.10, 0.5, 0.4, 0.0, 0.0, 0.80, 0.0, 0, 0, 0, 0,   0, 0, 0, 0], // 恶作剧耿鬼+影子球!
  [6, 1.6, -0.20, 0.6, 0.5, 0.3, 0.0, 0.00, 0.6, 0, 0, 0, 0,   0, 4, 0, 0], // 伊布->月亮伊布发光金环!
];
for (const c of shots) {
  const addr = render(
    c[0], c[1], c[2], 0.1, c[3], c[4], c[5], c[6],
    c[7], c[8], c[9], c[10], c[11], c[12], c[13],
    0, c[14], c[15], c[16]
  );
  fs.writeSync(gridOut, new Uint8Array(memory.buffer, addr, 240 * 240 * 2));
}
fs.closeSync(gridOut);
console.log("Rendered 7-scene animation + 8-shot showcase grid!");
