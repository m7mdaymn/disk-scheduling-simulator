// Builds docs/Disk_Scheduling_Presentation.pptx from the exported results and figures.
// Run from the project folder after `disksim --demo --export` and make_figures.py:
//   npm install pptxgenjs     (once)
//   node docs/tools/build_slides.js
// Optional: set APPLY_THEME to the pptx skill's scripts/apply_theme.js to write the theme colours.
const fs = require("fs");
const path = require("path");
const pptxgen = require("pptxgenjs");

const ROOT = path.resolve(__dirname, "..", "..");
const RESULTS = path.join(ROOT, "results");
const FIGURES = path.join(ROOT, "docs", "figures");
const OUTPUT = process.env.DECK_OUTPUT || path.join(ROOT, "docs", "Disk_Scheduling_Presentation.pptx");

// ---------- data ------------------------------------------------------------------
function readCsv(file) {
  const [header, ...lines] = fs.readFileSync(file, "utf8").trim().split(/\r?\n/);
  const keys = header.split(",");
  return lines.map((line) => Object.fromEntries(line.split(",").map((v, i) => [keys[i], v])));
}
const ml = Object.fromEntries(readCsv(path.join(RESULTS, "ml_evaluation.csv")).map((r) => [r.item, r.value]));
const recommendations = readCsv(path.join(RESULTS, "ml_recommendations.csv"));
const pct = (x, digits = 1) => `${(parseFloat(x) * 100).toFixed(digits)}%`;
const POLICIES = ["FCFS", "SSTF", "SCAN", "C-SCAN", "LOOK", "C-LOOK"];

// ---------- theme ------------------------------------------------------------------
const THEME = {
  name: "Disk Scheduling",
  headFontFace: "Cambria",
  bodyFontFace: "Calibri",
  colors: {
    dk1: "1A1A1A", lt1: "FFFFFF", dk2: "14263F", lt2: "EEF2F7",
    accent1: "257DE0", accent2: "F47230", accent3: "00B894", accent4: "F2A600", accent5: "6A4CE2", accent6: "008A17",
    hlink: "257DE0", folHlink: "6A4CE2",
  },
};

const pres = new pptxgen();
pres.layout = "LAYOUT_16x9"; // 10 x 5.625 in
pres.theme = { headFontFace: THEME.headFontFace, bodyFontFace: THEME.bodyFontFace };
pres.title = "Disk Scheduling Simulator - CSE353 Project 6";
const C = pres.SchemeColor;

const FOOTER = "CSE353 Operating Systems  |  Project 6  |  Disk Scheduling Simulator";

pres.defineSlideMaster({
  title: "TITLE_DARK",
  background: { color: C.text2 },
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.6, y: 0.9, w: 8.8, h: 1.0, fontSize: 44, bold: true,
      color: C.background1, valign: "bottom", margin: 0 }, text: "" } },
    { placeholder: { options: { name: "body", type: "body", x: 0.6, y: 2.0, w: 8.8, h: 0.6, fontSize: 18,
      color: C.background2, valign: "top", margin: 0 }, text: "" } },
  ],
});
pres.defineSlideMaster({
  title: "CONTENT",
  background: { color: C.background1 },
  margin: [0.5, 0.5, 0.6, 0.5],
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.5, y: 0.3, w: 9.0, h: 0.75, fontSize: 32, bold: true,
      color: C.text2, valign: "middle", margin: 0 }, text: "" } },
    { text: { text: FOOTER, options: { x: 0.5, y: 5.2, w: 7.0, h: 0.3, fontSize: 10, color: "7A8699", margin: 0 } } },
  ],
  slideNumber: { x: 9.0, y: 5.2, w: 0.5, h: 0.3, fontSize: 10, color: "7A8699", align: "right" },
});

// ---------- helpers ------------------------------------------------------------------
let slideCount = 0;
function contentSlide(section, title, notes) {
  const slide = pres.addSlide({ masterName: "CONTENT", sectionTitle: section });
  slide.addText(title, { placeholder: "title" });
  slide.addNotes(notes);
  slideCount += 1;
  return slide;
}

function badge(slide, x, y, label, size = 0.42, fill = C.text2) {
  slide.addShape(pres.shapes.OVAL, { x, y, w: size, h: size, fill: { color: fill }, line: { color: fill },
    objectName: `badge ${label}` });
  slide.addText(String(label), { x, y, w: size, h: size, fontSize: 14, bold: true, color: C.background1,
    align: "center", valign: "middle", margin: 0, isTextBox: true });
}

function card(slide, { x, y, w, h, number, title, body, fill = C.background2 }) {
  slide.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y, w, h, rectRadius: 0.08, fill: { color: fill },
    line: { color: fill }, objectName: `card ${title}` });
  const textX = number !== undefined ? x + 0.75 : x + 0.2;
  if (number !== undefined) badge(slide, x + 0.2, y + 0.2, number);
  slide.addText(title, { x: textX, y: y + 0.17, w: x + w - textX - 0.15, h: 0.45, fontSize: 18, bold: true,
    color: C.text2, valign: "middle", margin: 0, isTextBox: true });
  slide.addText(body, { x: x + 0.2, y: y + 0.72, w: w - 0.4, h: h - 0.85, fontSize: 14, color: C.text1,
    valign: "top", margin: 0, paraSpaceAfter: 4, isTextBox: true });
}

function stat(slide, { x, y, w, value, label, color = C.text2 }) {
  slide.addText(value, { x, y, w, h: 0.8, fontSize: 44, bold: true, color, fontFace: THEME.headFontFace,
    margin: 0, valign: "bottom", isTextBox: true });
  slide.addText(label, { x, y: y + 0.85, w, h: 0.6, fontSize: 14, color: C.text1, margin: 0, valign: "top", isTextBox: true });
}

function pngSize(file) {
  const buffer = fs.readFileSync(file);
  return { w: buffer.readUInt32BE(16), h: buffer.readUInt32BE(20) };
}
// Fit a figure inside a box, keeping its aspect ratio; returns the placed frame.
function figure(slide, name, box, altText) {
  const file = path.join(FIGURES, name);
  const size = pngSize(file);
  const scale = Math.min(box.w / size.w, box.h / size.h);
  const w = size.w * scale;
  const h = size.h * scale;
  const x = box.x + (box.w - w) / 2;
  slide.addImage({ path: file, x, y: box.y, w, h, altText, objectName: name });
  return { x, y: box.y, w, h };
}

function bullets(slide, items, box, fontSize = 14) {
  slide.addText(items.map((item, i) => ({ text: item, options: { bullet: true, breakLine: i < items.length - 1 } })),
    { ...box, fontSize, color: C.text1, valign: "top", margin: 0, paraSpaceAfter: 8, isTextBox: true });
}

// ---------- 1. title ------------------------------------------------------------------
pres.addSection({ title: "Introduction" });
{
  const slide = pres.addSlide({ masterName: "TITLE_DARK", sectionTitle: "Introduction" });
  slideCount += 1;
  slide.addText("Disk Scheduling Simulator", { placeholder: "title" });
  slide.addText("Six classical algorithms + a k-NN policy recommender", { placeholder: "body" });
  slide.addText("Operating Systems (CSE353)  |  Project 6  |  Fall 2026/2027  |  May University in Cairo", {
    x: 0.6, y: 2.65, w: 8.8, h: 0.35, fontSize: 14, color: C.background2, margin: 0, isTextBox: true });
  const team = [
    "Abdelrahman Hatem Mohamed Abd Elwanes", "Abdelrahman Nasser Mohammed Abdelwahab", "Mohamed Ayman Adel Hassn",
    "Mohamed Sayed Mohamed Sayed", "Mohammed Mahmoud Mohammed Said", "Tarek Magdy Mohamed Talaat Ali Mostafa",
    "Yousef Mohamed Elbadry Ali", "Ahmed Mohamed Eid", "Abdelrahman Ahmed Abdalatty Hassan", "Ahmed Nady Mohammed Shahat",
  ];
  const column = (names, x) => slide.addText(names.map((n, i) => ({ text: n, options: { breakLine: i < names.length - 1 } })),
    { x, y: 3.35, w: 4.3, h: 1.5, fontSize: 12, color: C.background1, margin: 0, valign: "top", paraSpaceAfter: 2, isTextBox: true });
  column(team.slice(0, 5), 0.6);
  column(team.slice(5), 5.1);
  slide.addText("Examiners: Dr. Hasan Ibrahim, Eng. Rawan, Eng. Habiba", { x: 0.6, y: 4.95, w: 8.8, h: 0.3,
    fontSize: 12, color: C.background2, italic: true, margin: 0, isTextBox: true });
  slide.addNotes("Introduce the team and the project: a simulator for the six classical disk-scheduling algorithms, with a small machine-learning recommender on top.");
}

// ---------- 2. what we built --------------------------------------------------------------
{
  const slide = contentSlide("Introduction", "What we built",
    "The head seek is the slowest part of a disk access, so the order of the requests matters. We built four things, in the order the brief asks: the algorithms, the head-movement view, the measures, and the ML recommender, which only gives hints.");
  slide.addText("The order in which disk requests are served decides how far the head travels, and the seek is the slowest part of every disk access.",
    { x: 0.5, y: 1.1, w: 9.0, h: 0.6, fontSize: 16, italic: true, color: C.text2, margin: 0, isTextBox: true });
  const items = [
    ["Six algorithms", "FCFS, SSTF, SCAN, C-SCAN, LOOK and C-LOOK in C++17"],
    ["Head movement", "Text charts in the console, SVG charts in the browser"],
    ["Measures", "Seek distance, waiting time, starvation and fairness"],
    ["k-NN recommender", "Suggests a policy, then checks it against the measured best"],
  ];
  items.forEach(([title, body], i) => {
    const x = 0.5 + i * 2.31;
    slide.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y: 1.95, w: 2.08, h: 2.95, rectRadius: 0.08,
      fill: { color: C.background2 }, line: { color: C.background2 }, objectName: `card ${title}` });
    badge(slide, x + 0.2, 2.15, i + 1);
    slide.addText(title, { x: x + 0.2, y: 2.75, w: 1.7, h: 0.6, fontSize: 18, bold: true, color: C.text2, margin: 0,
      valign: "top", isTextBox: true });
    slide.addText(body, { x: x + 0.2, y: 3.4, w: 1.7, h: 1.35, fontSize: 14, color: C.text1, margin: 0, valign: "top",
      isTextBox: true });
  });
}

// ---------- 3. algorithms -------------------------------------------------------------------
pres.addSection({ title: "Classical algorithms" });
{
  const slide = contentSlide("Classical algorithms", "The six classical algorithms",
    "Go through the six rules. FCFS is fair but zig-zags. SSTF is greedy and can starve. SCAN is the elevator. C-SCAN sweeps one way and jumps back. LOOK and C-LOOK are SCAN and C-SCAN without the trip to the disk edge.");
  const algorithms = [
    ["FCFS", "Serve in arrival order", "Head zig-zags across the disk"],
    ["SSTF", "Closest request next", "Far requests can starve"],
    ["SCAN", "Sweep to the end, then reverse", "Wasted trip to the edge"],
    ["C-SCAN", "Sweep to the end, jump back to 0", "Long return jump"],
    ["LOOK", "SCAN that turns at the last request", "Middle cylinders favoured"],
    ["C-LOOK", "Like C-SCAN, jump to the first request", "Jump still costs time"],
  ];
  algorithms.forEach(([name, rule, risk], i) => {
    const x = 0.5 + (i % 3) * 3.07;
    const y = 1.2 + Math.floor(i / 3) * 2.05;
    card(slide, { x, y, w: 2.86, h: 1.85, title: name, body: [
      { text: rule, options: { breakLine: true } },
      { text: `Risk: ${risk}`, options: { color: "B4471A", fontSize: 13 } },
    ] });
  });
}

// ---------- 4. design ------------------------------------------------------------------------
{
  const slide = contentSlide("Classical algorithms", "Design: one interface, one engine",
    "Every algorithm only answers one question: where should the head go next? The Simulator does all the moving, timing and recording, so every algorithm is five to fifteen lines and all of them are measured the same way. The layers only depend downward: the ML part uses the core but never changes it.");
  const layers = [
    ["app", "menu, demo, command line"],
    ["io", "tables, charts, CSV / SVG, files"],
    ["ml", "features, k-NN, data set"],
    ["core", "algorithms, simulator, metrics"],
  ];
  layers.forEach(([name, text], i) => {
    const y = 1.25 + i * 0.93;
    const fill = i === 3 ? C.text2 : C.background2;
    slide.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 0.5, y, w: 4.1, h: 0.78, rectRadius: 0.08, fill: { color: fill },
      line: { color: fill }, objectName: `layer ${name}` });
    slide.addText([{ text: `${name}   `, options: { bold: true, fontSize: 18 } }, { text, options: { fontSize: 14 } }],
      { x: 0.7, y, w: 3.8, h: 0.78, color: i === 3 ? C.background1 : C.text2, valign: "middle", margin: 0, isTextBox: true });
  });
  slide.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 4.95, y: 1.25, w: 4.55, h: 1.75, rectRadius: 0.08,
    fill: { color: "1E1E1E" }, line: { color: "1E1E1E" }, objectName: "code box" });
  slide.addText([
    { text: "class SchedulingPolicy {", options: { breakLine: true } },
    { text: "  virtual Decision decide(", options: { breakLine: true } },
    { text: "      const HeadState& head,", options: { breakLine: true } },
    { text: "      const vector<Request>& ready,", options: { breakLine: true } },
    { text: "      int cylinders) const = 0;", options: { breakLine: true } },
    { text: "};" },
  ], { x: 5.15, y: 1.35, w: 4.2, h: 1.55, fontFace: "Courier New", fontSize: 12, color: "E6E6E6", margin: 0, valign: "middle", isTextBox: true });
  bullets(slide, [
    "Each algorithm is 5-15 lines: it only picks the next target",
    "The Simulator moves the head, keeps time and records results",
    "Same engine for all six, so the comparison is fair",
  ], { x: 4.95, y: 3.2, w: 4.55, h: 1.8 });
}

// ---------- 5. engine -----------------------------------------------------------------------
{
  const slide = contentSlide("Classical algorithms", "How a simulation runs",
    "The loop repeats until every request is served. Requests can arrive over time. Sweep algorithms re-plan when a request arrives on the way; FCFS and SSTF finish their current seek first. Time is counted in cylinders moved.");
  const steps = [
    ["Admit", "Requests whose arrival time has come join the queue"],
    ["Idle", "Nothing waiting? The head waits for the next arrival"],
    ["Decide", "Ask the algorithm where the head goes next"],
    ["Move & record", "Move the head, serve requests, log the path"],
  ];
  steps.forEach(([title, body], i) => {
    const x = 0.5 + i * 2.3;
    badge(slide, x + 0.75, 1.35, i + 1, 0.6);
    if (i < steps.length - 1) {
      slide.addShape(pres.shapes.LINE, { x: x + 1.45, y: 1.65, w: 1.5, h: 0, line: { color: "A9B6C8", width: 1.5, endArrowType: "triangle" },
        objectName: `arrow ${i + 1}` });
    }
    slide.addText(title, { x, y: 2.1, w: 2.1, h: 0.45, fontSize: 18, bold: true, color: C.text2, align: "center", margin: 0, isTextBox: true });
    slide.addText(body, { x, y: 2.6, w: 2.1, h: 1.0, fontSize: 14, color: C.text1, align: "center", margin: 0, valign: "top", isTextBox: true });
  });
  slide.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 0.5, y: 3.95, w: 9.0, h: 0.95, rectRadius: 0.08, fill: { color: C.background2 },
    line: { color: C.background2 }, objectName: "timing model" });
  slide.addText([
    { text: "Timing model: ", options: { bold: true } },
    { text: "moving the head 1 cylinder = 1 time unit, so seek time equals seek distance. Waiting time = time served - time arrived. The C-SCAN / C-LOOK return jump is counted by default and can be switched off." },
  ], { x: 0.7, y: 3.95, w: 8.6, h: 0.95, fontSize: 14, color: C.text1, valign: "middle", margin: 0, isTextBox: true });
}

// ---------- 6. verification ------------------------------------------------------------------
pres.addSection({ title: "Results" });
{
  const slide = contentSlide("Results", "Verified against the textbook",
    "We reproduce every textbook total for the Silberschatz example. The 22 automated tests also check, on 400 random workloads, that every request is served once and that the head path is continuous.");
  slide.addText("Head 53, queue 98 183 37 122 14 124 65 67, cylinders 0-199 (moving up unless marked)", {
    x: 0.5, y: 1.15, w: 9.0, h: 0.35, fontSize: 14, color: C.text1, margin: 0, isTextBox: true });
  const header = ["FCFS", "SSTF", "SCAN down", "SCAN", "C-SCAN", "LOOK", "LOOK down", "C-LOOK"]
    .map((t) => ({ text: t, options: { bold: true, color: C.background1, fill: { color: C.text2 }, align: "center" } }));
  const row = ["640", "236", "236", "331", "382", "299", "208", "322"].map((t) => ({ text: t, options: { align: "center", bold: true } }));
  const noJump = ["", "", "", "", "183 *", "", "", "153 *"].map((t) => ({ text: t, options: { align: "center", color: "5A6478" } }));
  slide.addTable([header, row, noJump], { x: 0.5, y: 1.6, w: 9.0, colW: Array(8).fill(1.125), fontSize: 14, color: C.text1,
    border: { type: "solid", pt: 0.75, color: "C8D1DD" }, rowH: 0.42, valign: "middle" });
  slide.addText("* without counting the return jump", { x: 0.5, y: 2.95, w: 5, h: 0.3, fontSize: 12, italic: true, color: "5A6478", margin: 0, isTextBox: true });
  stat(slide, { x: 0.5, y: 3.35, w: 2.8, value: "22 / 22", label: "unit tests pass" });
  stat(slide, { x: 3.6, y: 3.35, w: 2.8, value: "400", label: "random workloads checked per policy" });
  stat(slide, { x: 6.7, y: 3.35, w: 2.8, value: "0", label: "compiler warnings (/W4)" });
}

// ---------- 7. head movement ------------------------------------------------------------------
{
  const slide = contentSlide("Results", "Head movement on the textbook queue",
    "Time grows downward, like the textbook figures. FCFS crosses the disk again and again. SSTF stays local first. SCAN goes all the way to 199; LOOK turns at 183. The dashed lines are the C-SCAN and C-LOOK return jumps.");
  figure(slide, "head_movement_textbook.png", { x: 0.5, y: 1.1, w: 9.0, h: 4.0 }, "Head movement of the six algorithms on the textbook queue");
}

// ---------- 8. same queues ---------------------------------------------------------------------
{
  const slide = contentSlide("Results", "No single algorithm wins everywhere",
    "Six workloads, every algorithm on each. 1.00 is the best on that row. SSTF and LOOK are usually best, FCFS is only as good on already-sorted requests, and C-LOOK suffers when requests keep arriving.");
  figure(slide, "relative_seek_heatmap.png", { x: 0.5, y: 1.2, w: 5.9, h: 3.8 }, "Total seek relative to the best policy per workload");
  bullets(slide, [
    "SSTF and LOOK are usually best",
    "Sorted requests: all six tie, so FCFS is as good",
    "Requests arriving over time: C-LOOK is 1.81x the best",
    "FCFS is up to 8.9x worse on clustered queues",
  ], { x: 6.7, y: 1.3, w: 2.8, h: 3.7 });
}

// ---------- 9. starvation ----------------------------------------------------------------------
{
  const slide = contentSlide("Results", "SSTF can starve far requests",
    "One request at cylinder 190 and a stream of 120 requests near the head. SSTF keeps picking the close ones, so the far request waits 574 time units. Every sweeping algorithm reaches it on the first sweep after 90. This is the same throughput-versus-fairness trade-off as SJF and aging in CPU scheduling.");
  stat(slide, { x: 0.5, y: 1.15, w: 2.6, value: "574", label: "SSTF: wait of the far request", color: "C2410C" });
  stat(slide, { x: 3.4, y: 1.15, w: 2.6, value: "90", label: "SCAN / LOOK: same request" });
  stat(slide, { x: 6.3, y: 1.15, w: 3.2, value: "0.052", label: "SSTF Jain fairness (1 = equal)" });
  figure(slide, "starvation.png", { x: 0.5, y: 2.75, w: 9.0, h: 2.35 }, "Waiting time of the far request and the worst wait per policy");
}

// ---------- 10. ML method ------------------------------------------------------------------------
pres.addSection({ title: "ML add-on" });
{
  const slide = contentSlide("ML add-on", "How the recommender learns",
    "We generate 3000 workloads from five patterns and run all six classical algorithms on each. The label is the policy that measured best. Ten features describe a queue. k-NN finds the most similar training queues and they vote. k is chosen by cross-validation, and 25 percent of the data is held back for testing.");
  const steps = [
    ["Generate", "3000 workloads, 5 patterns, 30% with arrival times"],
    ["Label", "Run all 6 policies; best one is the label"],
    ["Describe", "10 features: length, spread, locality, ..."],
    ["Learn", "k-NN, distance-weighted vote, k by 5-fold CV"],
    ["Hint", "Recommend a policy for a new queue"],
    ["Verify", "Simulate all 6 and compare with the hint"],
  ];
  steps.forEach(([title, body], i) => {
    const x = 0.5 + (i % 3) * 3.07;
    const y = 1.2 + Math.floor(i / 3) * 1.75;
    card(slide, { x, y, w: 2.86, h: 1.55, number: i + 1, title, body,
      fill: i >= 4 ? "FDE7DC" : C.background2 });
  });
  slide.addText("The hint never changes a classical result: the simulation always decides.", { x: 0.5, y: 4.75, w: 9.0, h: 0.35,
    fontSize: 14, italic: true, bold: true, color: C.text2, margin: 0, isTextBox: true });
}

// ---------- 11. ML results -------------------------------------------------------------------------
{
  const slide = contentSlide("ML add-on", "k-NN beats every fixed choice",
    `On 750 unseen workloads the recommender picks an optimal policy ${pct(ml.optimal_rate)} of the time. The best fixed rule, always LOOK, reaches ${pct(ml.always_LOOK)}. When it misses, it is only ${parseFloat(ml.mean_regret_percent).toFixed(1)} percent worse on average. Optimal pick counts ties, because SCAN and LOOK are often equal.`);
  stat(slide, { x: 0.5, y: 1.2, w: 2.9, value: pct(ml.optimal_rate), label: `optimal picks (k = ${ml.chosen_k}, unseen data)`, color: "C2410C" });
  stat(slide, { x: 0.5, y: 2.5, w: 2.9, value: pct(ml.always_LOOK), label: "best fixed rule: always LOOK" });
  stat(slide, { x: 0.5, y: 3.8, w: 2.9, value: `${parseFloat(ml.mean_regret_percent).toFixed(1)}%`, label: "average gap to the best policy" });
  const labels = ["k-NN", ...POLICIES];
  const values = [parseFloat(ml.optimal_rate) * 100, ...POLICIES.map((p) => parseFloat(ml[`always_${p}`]) * 100)];
  slide.addChart(pres.charts.BAR, [{ name: "Optimal picks (%)", labels, values }], {
    x: 3.7, y: 1.15, w: 5.8, h: 3.9, barDir: "col",
    chartColors: [THEME.colors.accent2, ...Array(6).fill(THEME.colors.accent1)],
    showTitle: true, title: "Optimal picks on the test set: k-NN vs. always one policy (%)", titleFontSize: 13, titleColor: "1A1A1A",
    titleFontFace: "+mn-lt", showValue: true, dataLabelPosition: "outEnd", dataLabelFormatCode: "0.0", dataLabelFontSize: 11,
    dataLabelColor: "1A1A1A", dataLabelFontFace: "+mn-lt", catAxisLabelColor: "5A6478", valAxisLabelColor: "5A6478",
    catAxisLabelFontSize: 11, valAxisLabelFontSize: 10, catAxisLabelFontFace: "+mn-lt", valAxisLabelFontFace: "+mn-lt",
    valAxisMaxVal: 100, valAxisMinVal: 0, valGridLine: { color: "E3E8EF", size: 0.75 }, catGridLine: { style: "none" },
    showLegend: false, barGapWidthPct: 60,
  });
}

// ---------- 12. where it does not help ---------------------------------------------------------------
{
  const unseen1 = recommendations.find((r) => r.workload.startsWith("unseen-1-"));
  const optimalCount = recommendations.filter((r) => r.optimal === "1").length;
  const slide = contentSlide("ML add-on", "Where the prediction does not help",
    "We show the failures too. On one unseen clustered queue the hint is 53 percent worse than the best. When the return jump is free, C-LOOK almost always wins and the model cannot beat simply always using C-LOOK. Most mistakes are SSTF versus LOOK, which are usually within a few cylinders of each other.");
  card(slide, { x: 0.5, y: 1.25, w: 2.86, h: 2.6, title: "A clear miss", body: [
    { text: `${parseFloat(unseen1.regret_percent).toFixed(1)}%`, options: { fontSize: 32, bold: true, color: "C2410C", breakLine: true } },
    { text: `worse than the best on ${unseen1.workload}: ${unseen1.recommended} recommended, ${unseen1.measured_best} was best` },
  ] });
  card(slide, { x: 3.57, y: 1.25, w: 2.86, h: 2.6, title: "One policy wins", body: [
    { text: "96.1% vs 96.7%", options: { fontSize: 26, bold: true, color: "C2410C", breakLine: true } },
    { text: "with --no-jump, k-NN is slightly below simply always using C-LOOK" },
  ] });
  card(slide, { x: 6.64, y: 1.25, w: 2.86, h: 2.6, title: "Close neighbours", body: [
    { text: "SSTF vs LOOK", options: { fontSize: 26, bold: true, color: C.text2, breakLine: true } },
    { text: "the most common mix-up: the two often differ by only a few cylinders" },
  ] });
  slide.addText(`Demo summary: ${optimalCount} of ${recommendations.length} recommendations were optimal (6 demo files + 10 fresh unseen queues).`,
    { x: 0.5, y: 4.15, w: 9.0, h: 0.6, fontSize: 16, color: C.text2, bold: true, margin: 0, valign: "middle", isTextBox: true });
}

// ---------- 13. demo ----------------------------------------------------------------------------------
pres.addSection({ title: "Demo and conclusion" });
{
  const slide = contentSlide("Demo and conclusion", "Live demo",
    "Run make, then the demo. It walks through every requirement in order: Part 1 to 4 for the classical algorithms, Part 5 for the ML. Then show the interactive menu with a queue from the audience.");
  slide.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 0.5, y: 1.2, w: 5.4, h: 3.75, rectRadius: 0.08, fill: { color: "1E1E1E" },
    line: { color: "1E1E1E" }, objectName: "terminal" });
  const commands = ["$ make && make test", "$ ./bin/disksim --demo --export", "$ ./bin/disksim", "$ ./bin/disksim --file data/textbook.txt \\", "      --policy SSTF", "$ ./bin/disksim --evaluate --no-jump"];
  slide.addText(commands.map((c, i) => ({ text: c, options: { breakLine: i < commands.length - 1 } })),
    { x: 0.75, y: 1.4, w: 5.0, h: 3.4, fontFace: "Courier New", fontSize: 14, color: "9FE6A0", margin: 0, valign: "top",
      paraSpaceAfter: 10, isTextBox: true });
  bullets(slide, [
    "Build and run the 22 tests",
    "All 5 demo parts + CSV/SVG charts",
    "Interactive menu: enter your own queue",
    "One algorithm with its head chart",
    "ML evaluation, return jump excluded",
  ], { x: 6.2, y: 1.35, w: 3.3, h: 3.6 });
}

// ---------- 14. conclusion ----------------------------------------------------------------------------
{
  const slide = pres.addSlide({ masterName: "TITLE_DARK", sectionTitle: "Demo and conclusion" });
  slideCount += 1;
  slide.addText("Conclusion", { placeholder: "title" });
  slide.addText("Thank you - questions?", { placeholder: "body" });
  const points = [
    ["Correct", "All six algorithms reproduce the textbook totals"],
    ["Trade-offs", "SSTF/LOOK seek least; SSTF can starve; sweeps bound the wait"],
    ["ML that stays honest", `k-NN ${pct(ml.optimal_rate)} optimal vs ${pct(ml.always_LOOK)} for the best fixed rule, always verified`],
  ];
  points.forEach(([title, body], i) => {
    const x = 0.6 + i * 3.0;
    slide.addText(title, { x, y: 3.0, w: 2.75, h: 0.45, fontSize: 18, bold: true, color: C.background1, margin: 0, isTextBox: true });
    slide.addText(body, { x, y: 3.5, w: 2.75, h: 1.2, fontSize: 14, color: C.background2, margin: 0, valign: "top", isTextBox: true });
  });
  slide.addNotes("Summarise: correct algorithms, visible trade-offs, and an ML hint that is measured honestly and never overrides the real simulation. Future work: rotational latency, real disk traces, aging for SSTF.");
}

// ---------- write ----------------------------------------------------------------------------------------
(async () => {
  await pres.writeFile({ fileName: OUTPUT });
  if (process.env.APPLY_THEME) {
    const { applyTheme } = require(process.env.APPLY_THEME);
    await applyTheme(OUTPUT, THEME);
  }
  console.log(`wrote ${OUTPUT} (${slideCount} slides)`);
})();
