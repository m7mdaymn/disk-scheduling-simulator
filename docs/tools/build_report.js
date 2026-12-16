// Builds docs/Disk_Scheduling_Report.docx from the exported results and figures.
// Run from the project folder after `disksim --demo --export` and make_figures.py:
//   npm install docx      (once)
//   node docs/tools/build_report.js
const fs = require("fs");
const path = require("path");
const {
  AlignmentType, BorderStyle, Document, Footer, HeadingLevel, ImageRun, LevelFormat, Packer, PageBreak,
  PageNumber, Paragraph, ShadingType, Table, TableCell, TableOfContents, TableRow, TextRun, WidthType,
} = require("docx");

const ROOT = path.resolve(__dirname, "..", "..");
const RESULTS = path.join(ROOT, "results");
const FIGURES = path.join(ROOT, "docs", "figures");
const OUTPUT = path.join(ROOT, "docs", "Disk_Scheduling_Report.docx");

const POLICIES = ["FCFS", "SSTF", "SCAN", "C-SCAN", "LOOK", "C-LOOK"];
const CONTENT_WIDTH = 9026; // A4 width minus two 1-inch margins, in DXA
const ACCENT = "1F4E79";
const HEADER_FILL = "DCE6F1";

// ---------- data -------------------------------------------------------------
function readCsv(file) {
  const [header, ...lines] = fs.readFileSync(file, "utf8").trim().split(/\r?\n/);
  const keys = header.split(",");
  return lines.map((line) => Object.fromEntries(line.split(",").map((v, i) => [keys[i], v])));
}
const textbook = Object.fromEntries(readCsv(path.join(RESULTS, "textbook", "comparison.csv")).map((r) => [r.policy, r]));
const starvation = Object.fromEntries(readCsv(path.join(RESULTS, "starvation_sstf", "comparison.csv")).map((r) => [r.policy, r]));
const ml = Object.fromEntries(readCsv(path.join(RESULTS, "ml_evaluation.csv")).map((r) => [r.item, r.value]));
const recommendations = readCsv(path.join(RESULTS, "ml_recommendations.csv"));
const pct = (x) => `${(parseFloat(x) * 100).toFixed(1)}%`;

// ---------- building blocks ----------------------------------------------------
const text = (value, options = {}) => new TextRun({ text: String(value), ...options });
const para = (content, options = {}) =>
  new Paragraph({ children: (Array.isArray(content) ? content : [content]).map((c) => (typeof c === "string" ? text(c) : c)), spacing: { after: 120 }, ...options });
const h1 = (title) => new Paragraph({ heading: HeadingLevel.HEADING_1, children: [text(title)] });
const h2 = (title) => new Paragraph({ heading: HeadingLevel.HEADING_2, children: [text(title)] });
const bullet = (content) => new Paragraph({ numbering: { reference: "bullets", level: 0 }, spacing: { after: 60 },
  children: (Array.isArray(content) ? content : [content]).map((c) => (typeof c === "string" ? text(c) : c)) });
const numbered = (list, content) => new Paragraph({ numbering: { reference: list, level: 0 }, spacing: { after: 60 },
  children: (Array.isArray(content) ? content : [content]).map((c) => (typeof c === "string" ? text(c) : c)) });
const bold = (value) => text(value, { bold: true });
const code = (value) => text(value, { font: "Consolas", size: 20 });
const pageBreak = () => new Paragraph({ children: [new PageBreak()] });

const border = { style: BorderStyle.SINGLE, size: 4, color: "A6A6A6" };
const borders = { top: border, bottom: border, left: border, right: border };

function table(headers, rows, widths) {
  const total = widths.reduce((a, b) => a + b, 0);
  const cell = (value, width, header) => new TableCell({
    borders, width: { size: width, type: WidthType.DXA },
    shading: header ? { fill: HEADER_FILL, type: ShadingType.CLEAR, color: "auto" } : undefined,
    margins: { top: 60, bottom: 60, left: 100, right: 100 },
    children: [new Paragraph({ children: [text(value, { bold: header, size: 19 })] })],
  });
  return new Table({
    width: { size: total, type: WidthType.DXA }, columnWidths: widths,
    rows: [
      new TableRow({ tableHeader: true, children: headers.map((h, i) => cell(h, widths[i], true)) }),
      ...rows.map((row) => new TableRow({ children: row.map((v, i) => cell(v, widths[i], false)) })),
    ],
  });
}
const spacer = () => new Paragraph({ spacing: { after: 60 }, children: [] });

function pngSize(file) {
  const buffer = fs.readFileSync(file);
  return { width: buffer.readUInt32BE(16), height: buffer.readUInt32BE(20) };
}
let figureNumber = 0;
function figure(name, caption, widthPx = 600) {
  const file = path.join(FIGURES, name);
  const { width, height } = pngSize(file);
  figureNumber += 1;
  return [
    new Paragraph({ alignment: AlignmentType.CENTER, spacing: { before: 120 }, keepNext: true, children: [
      new ImageRun({ type: "png", data: fs.readFileSync(file), transformation: { width: widthPx, height: Math.round(widthPx * height / width) },
        altText: { title: caption, description: caption, name } }),
    ] }),
    new Paragraph({ alignment: AlignmentType.CENTER, spacing: { after: 200 },
      children: [text(`Figure ${figureNumber}. `, { bold: true, size: 19 }), text(caption, { italics: true, size: 19 })] }),
  ];
}
let tableNumber = 0;
const tableCaption = (caption) => {
  tableNumber += 1;
  return new Paragraph({ spacing: { before: 120, after: 80 }, keepNext: true,
    children: [text(`Table ${tableNumber}. `, { bold: true, size: 19 }), text(caption, { italics: true, size: 19 })] });
};

// ---------- title page -----------------------------------------------------------
const team = [
  "Abdelrahman Hatem Mohamed Abd Elwanes", "Abdelrahman Nasser Mohammed Abdelwahab", "Mohamed Ayman Adel Hassn",
  "Mohamed Sayed Mohamed Sayed", "Mohammed Mahmoud Mohammed Said", "Tarek Magdy Mohamed Talaat Ali Mostafa",
  "Yousef Mohamed Elbadry Ali", "Ahmed Mohamed Eid", "Abdelrahman Ahmed Abdalatty Hassan", "Ahmed Nady Mohammed Shahat",
];
const centered = (value, options = {}, spacing = 120) =>
  new Paragraph({ alignment: AlignmentType.CENTER, spacing: { after: spacing }, children: [text(value, options)] });

const titlePage = [
  centered("May University in Cairo", { size: 28, bold: true }, 60),
  centered("Faculty of Engineering - Computer Engineering Program", { size: 24 }, 60),
  centered("Operating Systems (CSE353) - Fall 2026/2027", { size: 24 }, 1200),
  centered("Course Project 6", { size: 28, color: ACCENT }, 120),
  centered("Disk Scheduling Simulator", { size: 52, bold: true, color: ACCENT }, 120),
  centered("FCFS, SSTF, SCAN, C-SCAN, LOOK and C-LOOK with a k-NN policy recommender", { size: 24, italics: true }, 1000),
  centered("Team members", { size: 24, bold: true }, 100),
  ...team.map((name) => centered(name, { size: 22 }, 40)),
  new Paragraph({ spacing: { after: 600 }, children: [] }),
  centered("Examiners: Dr. Hasan Ibrahim, Eng. Rawan, Eng. Habiba", { size: 22 }, 60),
  pageBreak(),
];

// ---------- body -----------------------------------------------------------------
const body = [
  new Paragraph({ spacing: { after: 160 }, children: [text("Contents", { size: 32, bold: true, color: ACCENT })] }),
  new TableOfContents("Contents", { hyperlink: true, headingStyleRange: "1-2" }),
  para(text("Right-click the table and choose Update Field if page numbers are missing.", { italics: true, size: 18, color: "666666" })),
  pageBreak(),

  h1("1. Introduction"),
  para("A hard disk serves many I/O requests, and each request asks the read/write head to move to a cylinder. Moving the head (the seek) is the slowest part of a disk access, so the order in which waiting requests are served decides how much time is wasted. Disk scheduling is the part of the operating system's I/O scheduling that chooses this order."),
  para("This project builds a simulator that:"),
  bullet("implements the six classical algorithms FCFS, SSTF, SCAN, C-SCAN, LOOK and C-LOOK;"),
  bullet("shows the head movement as text charts in the console and as SVG charts;"),
  bullet("measures seek distance, waiting time, starvation and fairness;"),
  bullet("compares every algorithm on the same request queues;"),
  bullet("adds a small k-nearest-neighbours (k-NN) classifier that recommends which existing algorithm should work best for a queue, and checks the recommendation against the measured best algorithm."),
  para("The program is written in C++17 with only the standard library, in the same style as the lecture code, and builds with g++ on Linux (make) and with Visual Studio on Windows."),

  h1("2. Background: the six algorithms"),
  para("All algorithms receive the same input: the number of cylinders, the starting head position and direction, and a queue of cylinder requests (optionally with arrival times)."),
  tableCaption("The classical disk-scheduling algorithms"),
  table(["Algorithm", "Rule", "Strength", "Weakness"], [
    ["FCFS", "Serve requests in arrival order", "Simple; every request is served in turn", "Head zig-zags; long total seek"],
    ["SSTF", "Always go to the closest request", "Short seeks, low average wait", "Far requests can starve"],
    ["SCAN", "Sweep to the disk end, then reverse (elevator)", "Bounded wait, no starvation", "Wasted travel to the edge"],
    ["C-SCAN", "Sweep to the end, jump back to cylinder 0, sweep again", "More uniform waits", "Long return jump"],
    ["LOOK", "Like SCAN but reverse at the last request", "Saves SCAN's trip to the edge", "Middle cylinders favoured"],
    ["C-LOOK", "Like C-SCAN but turn at the last request and jump to the first", "Uniform and short", "Return jump still costs time"],
  ], [1200, 3000, 2413, 2413]),
  spacer(),

  h1("3. System design"),
  h2("3.1 Architecture"),
  para("The code is split into four layers. Each layer depends only on the layers before it:"),
  bullet([bold("core: "), "requests, workloads, the six algorithms, the simulation engine, metrics and comparison. It has no printing and no ML."]),
  bullet([bold("ml: "), "feature extraction, the k-NN classifier, the workload generator, evaluation and the recommender. It uses core but never changes it."]),
  bullet([bold("io: "), "console tables, text charts, CSV/SVG export and workload-file parsing."]),
  bullet([bold("app: "), "the interactive menu, the scripted demo, command-line parsing and safe input."]),
  h2("3.2 One interface for every algorithm"),
  para(["Every algorithm implements a single method, ", code("decide(head, ready, cylinders)"), ". It only answers the question \"where should the head go next?\". The answer (a ", code("Decision"), ") is either a seek to a cylinder, a seek to one specific request (FCFS and SSTF), or a circular return jump (C-SCAN and C-LOOK). Because of this each algorithm is only 5-15 lines long, and all of them are measured in exactly the same way."]),
  h2("3.3 The simulation engine"),
  para(["The ", code("Simulator"), " repeats the following steps until every request is served:"]),
  numbered("engine", "admit requests whose arrival time has come;"),
  numbered("engine", "if nothing is waiting, let the head idle until the next arrival;"),
  numbered("engine", "ask the algorithm for a decision and move the head. FCFS and SSTF travel straight to their chosen request. The sweep algorithms stop early when a new request arrives, so they can include it in the current sweep;"),
  numbered("engine", "record the served requests and every head movement."),
  para("Timing model: moving the head one cylinder takes one time unit, and rotational latency and transfer time are ignored. Time spent seeking therefore equals seek distance, just as CPU-scheduling examples count one time unit per unit of burst."),
  h2("3.4 Measures"),
  tableCaption("Measures reported for every schedule"),
  table(["Measure", "Definition"], [
    ["Total / average seek", "Cylinders travelled (in total / per request)"],
    ["Waiting time", "Time the head reaches the request minus its arrival time"],
    ["Max waiting time", "Worst-case wait: the starvation indicator"],
    ["Starved requests", "Requests that waited longer than a threshold (default 2 x cylinders, the longest a SCAN request can wait)"],
    ["Wait standard deviation", "Spread of the waits; lower means fairer"],
    ["Jain's fairness index", "(sum w)^2 / (n * sum w^2); 1.0 means every request waited equally long"],
    ["Head reversals", "How often the head changed direction"],
  ], [2600, 6426]),
  spacer(),
  para(["The C-SCAN and C-LOOK return jump is counted in seek distance by default, as in Silberschatz. The ", code("--no-jump"), " option, or the Settings menu, excludes it, so either convention can be shown."]),

  h1("4. Verification"),
  para("Every algorithm was checked against the classic textbook example (head at 53, queue 98 183 37 122 14 124 65 67, cylinders 0-199). The 22 automated unit tests check these totals. They also check, on 400 random workloads with and without arrival times, that every request is served exactly once and that the head path is continuous."),
  tableCaption("Textbook results reproduced by the simulator (head moving up unless stated)"),
  table(["FCFS", "SSTF", "SCAN (down)", "SCAN", "C-SCAN", "LOOK", "LOOK (down)", "C-LOOK"],
    [["640", "236", "236", "331", "382 (183*)", "299", "208", "322 (153*)"]], [1128, 1128, 1128, 1128, 1129, 1128, 1128, 1129]),
  para(text("* without counting the return jump", { italics: true, size: 18 })),

  h1("5. Results of the classical algorithms"),
  h2("5.1 Head movement"),
  ...figure("head_movement_textbook.png", "Head movement of all six algorithms on the textbook queue (time grows downward)."),
  tableCaption("All metrics on the textbook queue"),
  table(["Policy", "Total seek", "Avg wait", "Max wait", "Wait SD", "Jain", "Reversals"],
    POLICIES.map((p) => [p, textbook[p].total_seek, textbook[p].avg_wait, textbook[p].max_wait, textbook[p].wait_stddev,
      parseFloat(textbook[p].jain_fairness).toFixed(3), textbook[p].reversals]), [1300, 1300, 1300, 1300, 1300, 1213, 1313]),
  spacer(),
  ...figure("textbook_metrics.png", "Total seek distance and average waiting time on the textbook queue."),
  para("SSTF gives the shortest total seek on this queue. FCFS is almost three times worse because the head crosses the disk repeatedly. LOOK beats SCAN because it does not travel to cylinder 199. C-SCAN and C-LOOK pay for the return jump, but they never reverse direction while serving."),
  h2("5.2 Comparison on the same queues"),
  para("Six workload files were run through every algorithm: textbook, two dense clusters, already-sorted (sequential) access, requests near both disk edges, requests arriving over time, and a starvation scenario. Figure 3 shows each algorithm's total seek relative to the best algorithm on the same queue."),
  ...figure("relative_seek_heatmap.png", "Total seek of each algorithm relative to the best one on the same workload (1.00 = best)."),
  para("No single algorithm wins everywhere. SSTF and LOOK are usually best. On sequential access every algorithm is equal, so FCFS is just as good. When requests arrive over time, LOOK wins and C-LOOK becomes 1.81 times worse, because its jump sends the head away from new requests."),
  h2("5.3 Starvation and fairness"),
  para("The starvation_sstf workload has one far request (cylinder 190) and a steady stream of 120 requests close to the head, arriving every 4 time units. SSTF keeps choosing the close requests, so the far request waits until the stream ends."),
  ...figure("starvation.png", "SSTF starves the far request (574 time units); the sweeping algorithms serve it on the first sweep (90)."),
  para(`SSTF has the lowest average wait (${starvation.SSTF.avg_wait}) but the worst maximum wait (${starvation.SSTF.max_wait}), and its Jain fairness index falls to ${parseFloat(starvation.SSTF.jain_fairness).toFixed(3)}. SCAN and LOOK keep every request below the threshold. This is the classic trade-off between throughput and fairness from the lectures, the same one aging addresses in CPU scheduling.`),

  h1("6. ML add-on: k-NN policy recommender"),
  h2("6.1 Method"),
  numbered("ml", [bold("Data. "), "3000 workloads are generated from five patterns: uniform, clustered, sequential, edge-heavy and near-head. Each has 5-40 requests on disks of 200-5000 cylinders, and 30% of them have arrival times. A fixed seed (2026) makes the data reproducible."]),
  numbered("ml", [bold("Labels. "), "All six classical algorithms are simulated on each workload. The label is the algorithm that measured best for the chosen objective. The default objective is \"balanced\": 50% total seek + 25% average wait + 25% worst wait, each relative to the best value. So the model only ever recommends one of the existing algorithms."]),
  numbered("ml", [bold("Features. "), "Ten numbers describe a queue (Table 5). All are standardised to mean 0 and standard deviation 1, so no feature dominates the distance."]),
  numbered("ml", [bold("Model. "), "k-NN with Euclidean distance. Each of the k nearest training workloads votes with weight 1/distance, and on a tie the nearest neighbour decides. k is chosen by 5-fold cross-validation on the training set."]),
  numbered("ml", [bold("Testing. "), "75% of the workloads are used for training and 25% (750) are held out and never seen during training."]),
  numbered("ml", [bold("Safety. "), "The recommendation is shown first, as a hint only. The classical simulation then runs all six algorithms and reports whether the hint matches the measured best. A unit test checks that the ML part never changes any classical result."]),
  tableCaption("Features used by the k-NN classifier"),
  table(["Feature", "Meaning"], [
    ["queue_length", "Number of requests"],
    ["spread", "(max - min cylinder) / disk size"],
    ["clustering", "Coefficient of variation of the gaps between sorted requests (high = clustered)"],
    ["order_locality", "Mean jump between consecutive requests in arrival order / disk size (the cost of FCFS)"],
    ["monotonicity", "Share of consecutive arrivals moving in the head's direction (sequential access)"],
    ["head_position", "Head cylinder / disk size"],
    ["ahead_fraction", "Share of requests in front of the head"],
    ["head_in_range", "Head position inside [min, max] of the requests, seen from its direction"],
    ["edge_gap_ahead", "Distance from the last request ahead to the disk edge (SCAN's extra trip)"],
    ["arrival_spread", "Last arrival time / disk size (0 = all present at the start)"],
  ], [2300, 6726]),
  spacer(),
  h2("6.2 Results"),
  ...figure("ml_cross_validation.png", "Validation score for each k; k = 7 was chosen.", 420),
  para(["Because several algorithms often tie (for example, SCAN equals LOOK when requests reach the disk edge), two accuracy numbers are reported. ", bold("Exact match"), " counts the prediction correct only if it names the labelled algorithm. ", bold("Optimal pick"), " counts it correct if the predicted algorithm scores as well as the best one."]),
  tableCaption("Recommender performance on 750 unseen workloads (seed 2026)"),
  table(["Measure", "Value"], [
    ["Chosen k", ml.chosen_k],
    ["Exact match with measured best", pct(ml.accuracy)],
    ["Optimal pick (ties count)", pct(ml.optimal_rate)],
    ["Average regret vs. best", `${parseFloat(ml.mean_regret_percent).toFixed(2)}%`],
    ["Best fixed strategy (always LOOK)", pct(ml.always_LOOK)],
  ], [5000, 4026]),
  spacer(),
  ...figure("ml_vs_baselines.png", "The recommender against always using one fixed algorithm."),
  para(`The recommender makes an optimal choice in ${pct(ml.optimal_rate)} of unseen workloads, against ${pct(ml.always_LOOK)} for the best fixed strategy (always LOOK) and ${pct(ml.always_SSTF)} for always SSTF. When it is wrong, the chosen algorithm is only ${parseFloat(ml.mean_regret_percent).toFixed(1)}% worse on average.`),
  ...figure("ml_confusion.png", "Confusion matrix on the test set (rows = measured best, columns = prediction).", 400),
  para("Most errors are confusions between SSTF and LOOK, which behave similarly and often differ by only a few cylinders. C-SCAN was never the best algorithm on the test set when its return jump is counted, so the model never recommends it."),
  h2("6.3 Recommendation compared with the measured best"),
  tableCaption("Recommendations for the six demo workloads and ten fresh unseen workloads"),
  table(["Workload", "Recommended", "Vote share", "Measured best", "Optimal?", "Gap"],
    recommendations.map((r) => [r.workload, r.recommended, pct(r.confidence), r.measured_best, r.optimal === "1" ? "yes" : "NO",
      `${parseFloat(r.regret_percent).toFixed(1)}%`]), [2700, 1350, 1150, 1500, 1100, 1226]),
  spacer(),
  h2("6.4 Where the prediction does not help"),
  bullet("On unseen-1-clustered the recommendation (SSTF) is 52.9% worse than the best (LOOK). Two near-identical queues can favour different algorithms, depending on which side of the head a cluster lies."),
  bullet("When one algorithm almost always wins, the classifier adds nothing. With the return jump not counted (--no-jump), C-LOOK is best in 96.7% of the test workloads and the recommender reaches 96.1%, slightly below simply always using C-LOOK."),
  bullet("Changing the objective changes the labels, so the model must be retrained. Each objective gives similar gains: seek 75.9% vs. 70.1% for always LOOK, and wait 75.6% vs. 66.4% for always SSTF."),

  h1("7. How to run"),
  tableCaption("Main commands"),
  table(["Command", "Purpose"], [
    ["make  /  build.bat", "Build the program and the unit tests"],
    ["make test", "Run the 22 unit tests"],
    ["disksim", "Interactive menu: enter, load or generate a workload; run one or all algorithms; ML; export; settings"],
    ["disksim --demo --export", "Walk through every project requirement and write CSV files and SVG charts"],
    ["disksim --file data/textbook.txt [--policy SSTF]", "Compare all algorithms on a file, or run one"],
    ["disksim --evaluate [--objective seek|wait|balanced]", "Train and evaluate the recommender"],
  ], [4300, 4726]),
  spacer(),

  h1("8. Conclusion"),
  para("The simulator reproduces the textbook results for all six algorithms and makes their trade-offs visible. SSTF and LOOK give the shortest seeks, SSTF can starve far requests, and the sweeping algorithms bound the worst-case wait. FCFS is only competitive when the requests are already in order. Comparing all algorithms on the same queues shows that no single algorithm is best for every workload."),
  para("The k-NN add-on uses this fact. It learns from simulated workloads which algorithm suits a queue, and it beats every fixed choice (76.1% optimal picks vs. 68.7%). It stays strictly advisory: the classical simulation always produces the real answer and checks the hint."),
  para("Possible extensions are to model rotational latency, to use real disk traces for training, and to add aging to SSTF to remove its starvation."),

  h1("References"),
  numbered("refs", "A. Silberschatz, P. B. Galvin, G. Gagne, Operating System Concepts, 10th ed., Wiley - Chapter 11, Mass-Storage Structure (disk scheduling)."),
  numbered("refs", "CSE353 Operating Systems lectures and section sheets, May University in Cairo, Fall 2026/2027 (processes, CPU scheduling, starvation and aging)."),
  numbered("refs", "R. Jain, D. Chiu, W. Hawe, A Quantitative Measure of Fairness and Discrimination for Resource Allocation in Shared Computer Systems, DEC TR-301, 1984."),
  numbered("refs", "T. Cover, P. Hart, Nearest Neighbor Pattern Classification, IEEE Transactions on Information Theory, 1967."),
];

// ---------- document -------------------------------------------------------------
const doc = new Document({
  creator: "CSE353 Project 6 team",
  title: "Disk Scheduling Simulator - Project Report",
  styles: {
    default: { document: { run: { font: "Arial", size: 22 } } },
    paragraphStyles: [
      { id: "Heading1", name: "Heading 1", basedOn: "Normal", next: "Normal", quickFormat: true,
        run: { font: "Arial", size: 32, bold: true, color: ACCENT }, paragraph: { spacing: { before: 360, after: 160 }, keepNext: true, outlineLevel: 0 } },
      { id: "Heading2", name: "Heading 2", basedOn: "Normal", next: "Normal", quickFormat: true,
        run: { font: "Arial", size: 26, bold: true, color: "2E75B6" }, paragraph: { spacing: { before: 240, after: 120 }, keepNext: true, outlineLevel: 1 } },
    ],
  },
  numbering: {
    config: [
      { reference: "bullets", levels: [{ level: 0, format: LevelFormat.BULLET, text: "•", alignment: AlignmentType.LEFT,
        style: { paragraph: { indent: { left: 720, hanging: 360 } } } }] },
      ...["engine", "ml", "refs"].map((reference) => ({ reference, levels: [{ level: 0, format: LevelFormat.DECIMAL,
        text: reference === "refs" ? "[%1]" : "%1.", alignment: AlignmentType.LEFT,
        style: { paragraph: { indent: { left: 720, hanging: 360 } } } }] })),
    ],
  },
  sections: [{
    properties: { page: { size: { width: 11906, height: 16838 }, margin: { top: 1440, right: 1440, bottom: 1440, left: 1440 } } },
    footers: { default: new Footer({ children: [new Paragraph({ alignment: AlignmentType.CENTER,
      children: [text("CSE353 Project 6 - Disk Scheduling Simulator   |   page ", { size: 18, color: "808080" }),
        new TextRun({ children: [PageNumber.CURRENT], size: 18, color: "808080" })] })] }) },
    children: [...titlePage, ...body],
  }],
});

Packer.toBuffer(doc).then((buffer) => {
  fs.writeFileSync(OUTPUT, buffer);
  console.log("wrote", OUTPUT);
});
