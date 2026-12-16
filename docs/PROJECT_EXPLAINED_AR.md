# الشرح الكامل لمشروع Disk Scheduling Simulator

**من الصفر لحد آخر سطر — Operating Systems (CSE353), Project 6**

> الملف ده معمول عشانك إنت: يشرح **كل فكرة وكل فايل وكل function** في المشروع، بالترتيب اللي يخليك تفهم وتذاكر وتعرف تجاوب في المناقشة.
> اقراه بالترتيب. كل جزء بيعتمد على اللي قبله.

---

## الفهرس

1. [الفكرة في دقيقة](#1-الفكرة-في-دقيقة)
2. [المفاهيم الأساسية (Disk, Cylinder, Head, Seek)](#2-المفاهيم-الأساسية)
3. [الست خوارزميات بالأرقام على مثال الكتاب](#3-الست-خوارزميات-بالأرقام-على-مثال-الكتاب)
4. [المقاييس (Metrics) وإزاي بتتحسب](#4-المقاييس-metrics-وإزاي-بتتحسب)
5. [جزء الـ ML (k-NN) بالبلدي](#5-جزء-الـ-ml-k-nn-بالبلدي)
6. [هيكل المشروع ولماذا اتقسم كده](#6-هيكل-المشروع-ولماذا-اتقسم-كده)
7. [البرنامج بيمشي إزاي من أول `main` لحد النتيجة](#7-البرنامج-بيمشي-إزاي)
8. [شرح الفايلات واحد واحد — طبقة core](#8-طبقة-core)
9. [شرح الفايلات — طبقة ml](#9-طبقة-ml)
10. [شرح الفايلات — طبقة io](#10-طبقة-io)
11. [شرح الفايلات — طبقة app و main](#11-طبقة-app-و-main)
12. [الاختبارات tests](#12-الاختبارات-tests)
13. [ملفات الداتا data](#13-ملفات-الداتا-data)
14. [ملفات البناء build.bat / Makefile / CMake](#14-ملفات-البناء)
15. [فولدر docs والتقرير والسلايدز](#15-فولدر-docs)
16. [قاموس C++ — كل حاجة في اللغة استخدمناها](#16-قاموس-c)
17. [النتائج ومعناها](#17-النتائج-ومعناها)
18. [أسئلة المناقشة المتوقعة + إجاباتها](#18-أسئلة-المناقشة-المتوقعة)
19. [إزاي تشغّل كل حاجة](#19-إزاي-تشغل-كل-حاجة)

---

## 1. الفكرة في دقيقة

المشروع رقم 6 في الـ brief اسمه **Disk Scheduling** وطالب 3 حاجات:

| المطلوب في الـ brief | اتعمل فين |
|---|---|
| **Core**: نفّذ FCFS, SSTF, SCAN, C-SCAN, LOOK, C-LOOK، ووضّح حركة الـ head، واحسب الـ seek distance والـ waiting time والـ starvation/fairness | `src/core/` + `src/io/ConsoleView.cpp` (الرسمة) + `src/core/Metrics.cpp` |
| **ML add-on**: classifier صغير (k-NN) يرشّح واحدة من الـ policies الموجودة، بـ features زي locality, queue length, cylinder spread | `src/ml/` |
| **Demonstrate**: قارن كل الـ policies على **نفس** الـ queues، وورّي الـ recommendation لوحدها وشوف هل هي فعلاً الأحسن ولا لأ | `src/app/Commands.cpp` (الـ `--demo`) |

يعني ببساطة: البرنامج **بيحاكي (simulate)** رأس الهارد ديسك وهو بيتحرك يخدم طلبات القراءة/الكتابة، بست طرق مختلفة، ويقيس كل طريقة، وبعدين فيه موديل ML صغير بيبص على شكل الطلبات ويقول "أنا شايف إن الطريقة الفلانية هتبقى الأحسن هنا"، والبرنامج يتأكد بالمحاكاة الحقيقية هل كلامه صح.

**اللغة**: C++17 بالـ standard library بس (زي المحاضرات اللي بتستخدم C++ على Linux). مفيش أي مكتبة خارجية.

---

## 2. المفاهيم الأساسية

### الهارد ديسك من جوه
- الهارد فيه أطباق (platters) بتلف، وعليها **tracks** دواير.
- كل الـ tracks اللي فوق بعض بنفس الرقم على كل الأطباق اسمها **cylinder**. إحنا بنرقّم الـ cylinders من `0` لحد `cylinders-1` (مثلاً 0..199).
- فيه **head** (ذراع) بيتحرك يمين وشمال بين الـ cylinders عشان يقرا.
- الحركة دي اسمها **seek**، وهي أبطأ حاجة في الهارد. عشان كده الـ OS بيرتّب الطلبات بحيث الـ head يتحرك أقل مسافة ممكنة. ده هو **Disk Scheduling**.

### الـ Request
كل طلب I/O = "عايز أوصل للـ cylinder رقم X". عندنا كمان **وقت وصول (arrival)** للطلب: إمتى دخل الـ queue. لو كل الطلبات موجودة من الأول يبقى arrival = 0 للكل.

### نموذج الوقت اللي إحنا عاملينه (مهم جداً للمناقشة)
- **تحريك الـ head بمقدار cylinder واحد = وحدة زمن واحدة.**
- بنتجاهل الـ rotational latency والـ transfer time.
- النتيجة: **الوقت اللي اتصرف في الـ seek = مسافة الـ seek**.
- ده نفس الفكرة بتاعة محاضرات CPU scheduling لما كانوا بيقولوا burst time = عدد وحدات.

### Waiting time
`waiting = الوقت اللي الطلب اتخدم فيه − وقت وصوله`. يعني الطلب استنى قد إيه لحد ما الـ head وصله.

### Starvation
طلب **بيستنى كتير جداً** لأن الخوارزمية فضلت تفضّل طلبات تانية عليه. أشهر مثال: SSTF لو فيه طلبات قريبة بتيجي باستمرار، الطلب البعيد ممكن عمره ما يتخدم.

### Fairness
هل الطلبات استنت أوقات متقاربة ولا فيه طلبات استنت كتير وطلبات استنت قليل؟ بنقيسها بالـ standard deviation وبـ **Jain's fairness index**.

---

## 3. الست خوارزميات بالأرقام على مثال الكتاب

**مثال الكتاب (Silberschatz)**: الـ disk فيه 200 cylinder (0..199)، الـ head واقف عند **53** ورايح **up** (ناحية الأرقام الكبيرة)، والـ queue:

```
98, 183, 37, 122, 14, 124, 65, 67
```

### 3.1 FCFS — First Come First Served
**الفكرة**: اخدم الطلبات بترتيب وصولها بالظبط، من غير أي ذكاء.

```
53 → 98 → 183 → 37 → 122 → 14 → 124 → 65 → 67
45 + 85 + 146 + 85 + 108 + 110 + 59 + 2 = 640 cylinder
```
- **مميزات**: عادل جداً، مفيش starvation أبداً، بسيط.
- **عيوب**: الـ head بيروح وييجي كتير (zig-zag)، أكبر مسافة.
- أوقات الخدمة: 45, 130, 276, 361, 469, 579, 638, 640 → **متوسط الانتظار = 3138 / 8 = 392.25** (ده بالظبط اللي الـ test بيتأكد منه).

### 3.2 SSTF — Shortest Seek Time First
**الفكرة**: كل مرة روح لأقرب طلب للمكان اللي إنت فيه دلوقتي.

```
53 → 65 → 67 → 37 → 14 → 98 → 122 → 124 → 183
12 + 2 + 30 + 23 + 84 + 24 + 2 + 59 = 236 cylinder
```
- من 67: الأقرب 37 (مسافة 30) مش 98 (مسافة 31). عشان كده نزل.
- **مميزات**: مسافة قليلة جداً.
- **عيوب**: **starvation**. لو فيه طلبات قريبة بتيجي على طول، البعيد بيتنسي.
- **قاعدة التعادل في الكود بتاعنا**: لو طلبين على نفس المسافة، فضّل اللي في نفس اتجاه الحركة (عشان ما تلفّش على الفاضي)، ولو لسه متعادلين خد اللي وصل الأول.

### 3.3 SCAN (Elevator / الأسانسير)
**الفكرة**: امشي في اتجاه واحد واخدم كل اللي في طريقك **لحد آخر الديسك**، وبعدين اعكس.

ماشي **up**:
```
53 → 65 → 67 → 98 → 122 → 124 → 183 → 199(الحافة) → 37 → 14
(199−53) = 146   ثم   (199−14) = 185   → المجموع 331
```
ماشي **down** (المثال المشهور في الكتاب):
```
53 → 37 → 14 → 0(الحافة) → 65 → 67 → 98 → 122 → 124 → 183
53 + 183 = 236
```
- **مميزات**: مفيش starvation، أقصى انتظار محدود (لفة رايح جاي).
- **عيوب**: بيروح للحافة حتى لو مفيش طلبات هناك (مسافة ضايعة).

### 3.4 C-SCAN — Circular SCAN
**الفكرة**: اخدم وإنت رايح في اتجاه واحد بس. لما توصل للحافة، **اقفز** للحافة التانية من غير ما تخدم حاجة، وكمّل في نفس الاتجاه.

```
53 → 65 → 67 → 98 → 122 → 124 → 183 → 199 ⇒(قفزة)⇒ 0 → 14 → 37
146 + 199(القفزة) + 37 = 382
```
- لو **مش بنحسب القفزة**: 146 + 37 = **183**.
- **مميزات**: انتظار أكثر انتظاماً (uniform) من SCAN.
- **الـ toggle**: إنت اخترت "Count it, make it a toggle". يعني بنحسب القفزة افتراضياً (زي Silberschatz) وتقدر تلغيها بـ `--no-jump` أو من الـ Settings.

### 3.5 LOOK
**الفكرة**: زي SCAN بالظبط بس **مايروحش للحافة**؛ يعكس عند آخر طلب.

```
up:   53 → 65 → 67 → 98 → 122 → 124 → 183 → 37 → 14
      (183−53)=130  +  (183−14)=169  = 299
down: 53 → 37 → 14 → 65 → ... → 183
      39 + 169 = 208
```
- 208 هو أقل رقم في المثال كله (لو الاتجاه down)، وده الـ test بتاع "Best policy selection" بيتأكد منه.

### 3.6 C-LOOK
**الفكرة**: زي C-SCAN بس بيقف عند آخر طلب، ويقفز لـ **أول طلب** في الناحية التانية مش للحافة.

```
53 → 65 → ... → 183 ⇒(قفزة)⇒ 14 → 37
130 + 169(القفزة) + 23 = 322     (من غير القفزة: 153)
```

### جدول ملخص (مثال الكتاب، up، القفزة محسوبة)

| Policy | Total seek | Avg wait | Max wait |
|---|---|---|---|
| FCFS | 640 | 392.25 | 640 |
| SSTF | **236** | **109.50** | **236** |
| SCAN | 331 | 122.50 | 331 |
| C-SCAN | 382 | 135.25 | 382 |
| LOOK | 299 | 114.50 | 299 |
| C-LOOK | 322 | 120.25 | 322 |

(الأرقام دي طالعة فعلاً من البرنامج في `docs/demo_output.txt`.)

---

## 4. المقاييس (Metrics) وإزاي بتتحسب

كلها في `src/core/Metrics.cpp`. لكل policy بنحسب:

| المقياس | المعادلة | معناه |
|---|---|---|
| `totalSeek` | مجموع مسافات كل الحركات المحسوبة | كام cylinder الـ head مشي |
| `averageSeek` | `totalSeek / n` | متوسط لكل طلب |
| `averageWait` | `Σ wait / n` | متوسط الانتظار |
| `maxWait` | أكبر wait | **مؤشر الـ starvation** |
| `waitStdDev` | `sqrt( Σw²/n − mean² )` | تشتت الانتظار، أقل = أعدل |
| `fairnessIndex` (Jain) | `(Σw)² / (n · Σw²)` | 1.0 = الكل استنى نفس الوقت، كل ما يقل يبقى أظلم |
| `starvedCount` | عدد الطلبات اللي `wait > threshold` | الـ threshold افتراضياً `2 × cylinders` |
| `reversals` | كام مرة الـ head غيّر اتجاهه | استهلاك ميكانيكي |
| `finishTime` | وقت خدمة آخر طلب | |

**ليه الـ threshold = 2 × cylinders؟** لأن SCAN بيضمن إن أي طلب هيتخدم خلال لفة رايح جاي (أقل من 2 × عدد الـ cylinders). فأي حد استنى أكتر من كده يبقى اتظلم فعلاً. ممكن تغيّره بـ `--threshold N`.

**مثال**: في FCFS على مثال الكتاب، الـ threshold = 400، والطلبات اللي استنت 469, 579, 638, 640 → **starved = 4**.

### "الأحسن" يعني إيه؟ (Objective) — `Comparison.cpp`
3 اختيارات:
1. `MinSeek`: أقل total seek.
2. `MinAverageWait`: أقل متوسط انتظار.
3. `Balanced` (الافتراضي):
```
score = 0.50 × (seek+1)/(bestSeek+1)
      + 0.25 × (avgWait+1)/(bestAvgWait+1)
      + 0.25 × (maxWait+1)/(bestMaxWait+1)
```
- كل جزء = "إنت أسوأ من الأحسن بكام مرة". الأحسن في كل حاجة يجيب score = **1.000** بالظبط.
- الـ `+1` عشان لو الأحسن = 0 مانقسمش على صفر.
- **التعادل**: لو اتنين نفس الـ score → اللي الـ maxWait بتاعه أقل يكسب (أعدل)، ولو لسه متعادلين → ترتيب الكتاب (FCFS, SSTF, SCAN, ...).

---

## 5. جزء الـ ML (k-NN) بالبلدي

### الفكرة
مفيش policy واحدة هي الأحسن دايماً. لو الطلبات متجمعة → SSTF/LOOK كويسين. لو متسابة بالترتيب → FCFS كويس. لو على الأطراف → SCAN بيخسر عشان الحافة... إلخ.
فـ عملنا موديل بيتعلم: **"لما الـ queue شكلها كده، الـ policy الفلانية بتكسب"**.

### الخطوات (Pipeline)
1. **نولّد داتا**: 3000 workload عشوائي من 5 أشكال (patterns): uniform, clustered, sequential, edge-heavy, near-head. الـ seed = 2026 فالداتا هي هي كل مرة.
2. **نعمل label**: لكل workload نشغّل الست policies **بالمحاكاة الحقيقية** ونشوف مين كسب. ده الـ label.
3. **نطلّع features**: 10 أرقام بتوصف شكل الـ queue (شرحهم في الجزء 9).
4. **نقسم**: 75% train و 25% test (الـ test الموديل عمره ما يشوفه وهو بيتعلم).
5. **نختار k**: بـ 5-fold cross-validation من {1,3,5,7,9,11,15,21}.
6. **نقيس** على الـ test.

### k-NN نفسه
- **Training** = نحفظ الأمثلة بس (lazy learning). قبلها نعمل **standardization**: كل feature نطرح منه المتوسط ونقسم على الانحراف المعياري، عشان feature رقمه كبير (زي queue length = 40) مايغطّيش على feature رقمه صغير (زي spread = 0.3).
- **Prediction**: نحسب **Euclidean distance** بين الـ queue الجديدة وكل مثال في التدريب، ناخد أقرب **k**، وكل واحد منهم "يصوّت" للـ policy بتاعته بوزن `1/distance` (الأقرب صوته أعلى). اللي ياخد أعلى أصوات يكسب.
- **Confidence** = نسبة أصوات الكسبان من إجمالي الأصوات.

### ليه k-NN مش حاجة أعقد؟
- الـ brief قال "small k-NN classifier".
- سهل يتشرح، ومكتوب **from scratch** في 70 سطر من غير مكتبات.
- بيقدر يوريك **الدليل**: "دي أقرب 7 workloads شبهك وكانت الـ policy الأحسن فيهم كذا".

### المقاييس بتاعة الـ ML
- **Exact match (accuracy)**: الموديل قال نفس الـ policy اللي كسبت بالظبط.
- **Optimal pick**: الموديل قال policy **بنفس كفاءة** الأحسن (عشان ساعات SCAN و LOOK بيطلعوا نفس الرقم بالظبط، فلو قال SCAN والـ label كان LOOK ده مش غلط فعلياً).
- **Regret %**: لو غلط، غلط بكام في المية عن الأحسن.
- **Baselines**: نقارن بـ "دايماً استخدم LOOK"، "دايماً SSTF"... عشان نثبت إن الموديل بيضيف قيمة.

### النتيجة (balanced)
- k المختار = **7**
- Exact = **70.9%**، Optimal = **76.1%**، Regret = **3.34%**
- أحسن baseline: "always LOOK" = **68.7%** → الموديل أحسن بـ ~7.4 نقطة.
- **مهم**: الـ recommendation مجرد **hint**. المحاكاة الكلاسيكية هي اللي بتحكم في الآخر، والموديل عمره ما بيغيّر أرقامها (فيه test بيتأكد من ده).

---

## 6. هيكل المشروع ولماذا اتقسم كده

```
DiskSchedulingSimulator/
├── include/disksim/        ← الـ headers (.hpp): "إيه اللي موجود" (declarations)
│   ├── core/               ← قلب المحاكاة: الأنواع، الخوارزميات، الـ simulator، المقاييس
│   ├── ml/                 ← الـ features، k-NN، توليد الداتا، التقييم، الـ recommender
│   ├── io/                 ← قراءة/كتابة الفايلات، الطباعة، الجداول، CSV/SVG
│   └── app/                ← المنيو، الأوامر، الـ command line، الإعدادات
├── src/                    ← الـ implementation (.cpp): "بيشتغل إزاي"
│   ├── core/  (+ core/policies/ فيها خوارزمية في كل فايل)
│   ├── ml/
│   ├── io/
│   ├── app/
│   └── main.cpp            ← نقطة البداية
├── tests/                  ← 22 unit test + framework صغير معمول بإيدينا
├── data/                   ← 6 workloads جاهزة (مثال الكتاب، starvation، ...)
├── docs/                   ← التقرير، السلايدز، الصور، output الـ demo، وأدوات توليدهم
├── build.bat               ← بناء على Windows (MSVC)
├── Makefile                ← بناء على Linux (g++)
├── CMakeLists.txt          ← بناء بـ CMake (أي نظام)
└── README.md
```

### ليه 4 طبقات (layers)؟ — ده سؤال مناقشة أكيد
- **core** مايعرفش أي حاجة عن الشاشة أو الفايلات أو الـ ML. بياخد workload ويرجّع نتيجة. ده بيخليه سهل يتختبر.
- **ml** بيستخدم core (عشان يعمل labels) بس core مايعرفش إن فيه ml أصلاً.
- **io** بيعرض نتايج core و ml.
- **app** بيربط كله ببعض ويتكلم مع المستخدم.
- **الاتجاه واحد**: `app → io → ml → core`. مفيش طبقة تحت بتنادي طبقة فوق. ده اسمه **layered architecture** وبيقلل الـ coupling.

### ليه `.hpp` و `.cpp` منفصلين؟
- الـ `.hpp` = الـ **interface**: أي فايل عايز يستخدم حاجة يعمل `#include` للـ header بتاعها بس.
- الـ `.cpp` = الـ **implementation**: بيتعمله compile مرة واحدة.
- لو غيّرت implementation، الفايلات التانية مش محتاجة تتعمل compile تاني.

### ليه كل خوارزمية في فايل لوحدها؟
عشان كل واحدة صغيرة (10-20 سطر) وسهل تفتحها وتشرحها لوحدها في المناقشة. وده تطبيق لمبدأ **Single Responsibility**.

### Namespaces
- `disksim` ← core
- `disksim::ml` ← الـ ML
- `disksim::io` ← الطباعة والفايلات
- `disksim::app` ← التطبيق
- `disksim::detail` ← helpers داخلية للخوارزميات (مش للاستخدام برا)

---

## 7. البرنامج بيمشي إزاي

### من `main` للنتيجة (مثال: `disksim --file data/textbook.txt`)

```
main()
 ├─ parseCommandLine()          → يقرا الـ arguments ويطلع CommandLine{mode=Compare, workloadFile=...}
 ├─ resolveDataDirectory()      → يلاقي فولدر data حتى لو شغّلت البرنامج من مكان تاني
 └─ runCompareFile()
     ├─ io::loadWorkload()      → يقرا الفايل ويبني Workload ويعمل validate
     ├─ printWorkload()         → يطبع الـ workload
     └─ showComparison()
         └─ compareAllPolicies()
             └─ لكل policy من الست:
                 ├─ Simulator::run()      → يحرك الـ head ويرجّع ScheduleResult
                 └─ computeMetrics()      → يحسب المقاييس
         └─ printComparison()   → يطبع الجدول ويعلّم الأحسن
```

### قلب الموضوع: `Simulator::run` (الـ loop)

```
طول ما فيه طلبات ما اتخدمتش:
   1. admitArrivals(): ضيف أي طلب وقت وصوله جه (arrival <= time) للـ ready queue
   2. لو الـ ready فاضي → الـ head يستنى (idle) لحد وقت وصول الطلب الجاي
   3. اسأل الـ policy: decide(head, ready) → ترجّع Decision
   4. نفّذ الـ Decision:
        - Jump   → اقفز (C-SCAN/C-LOOK) واخدم اللي عند نقطة الوصول
        - Seek مع committedRequestId (FCFS/SSTF) → روح للطلب ده بالظبط واخدمه
        - Seek من غير committed (SCAN/LOOK/...) → امشي ناحية الهدف،
          ولو طلب جديد وصل في السكة اقف عند اللحظة دي عشان الـ policy تعيد التفكير
   5. سجّل الحركة (HeadMove) وأي طلب اتخدم (ServiceRecord)
```

**الفكرة الذكية في التصميم (Strategy pattern)**: الـ policy **ماتحركش الـ head بنفسها**. هي بس بتقول "روح فين". الـ Simulator هو اللي بيحرك ويسجل ويحسب الوقت. عشان كده كل الست خوارزميات بيشتركوا في نفس الـ engine ونفس المقاييس ونفس الرسومات، وكل خوارزمية بقت function واحدة صغيرة اسمها `decide`.


---

## 8. طبقة core

### 8.1 `include/disksim/core/Types.hpp` + `src/core/Types.cpp` — الأنواع الأساسية

```cpp
using Time = long long;
```
- اسم مستعار (alias) لـ `long long`. استخدمنا `long long` عشان الأوقات ممكن تكبر (workload فيه 5000 cylinder و40 طلب ممكن يعدي حدود `int` في الحسابات). وكتابة `Time` بدل `long long` بتوضح المعنى.

```cpp
enum class Direction { Up, Down };
```
- `Up` = ناحية الأرقام الكبيرة، `Down` = ناحية 0.
- `enum class` (مش `enum` عادي) عشان مايتحولش لـ int لوحده، ولازم تكتب `Direction::Up`، وده أأمن.

الـ functions المساعدة (في `Types.cpp`):
- `opposite(d)` → يرجّع الاتجاه العكسي.
- `stepOf(d)` → `+1` لـ Up و `-1` لـ Down. بنستخدمها في حسابات زي "هل الطلب قدامي؟": `(cylinder − head) × stepOf(dir) > 0`.
- `toString(d)` → `"up"` أو `"down"` للطباعة.

```cpp
struct Request { int id; int cylinder; Time arrival; };
```
- `id`: رقم الطلب (1، 2، 3...) بترتيب كتابته في الإدخال.
- `cylinder`: المكان المطلوب.
- `arrival`: إمتى دخل الـ queue (0 = موجود من الأول).

```cpp
struct Workload {
    std::string name = "workload";
    int cylinders = 200;
    int initialHead = 0;
    Direction initialDirection = Direction::Up;
    std::vector<Request> requests;
    int lastCylinder() const { return cylinders - 1; }
    bool hasArrivals() const;
    void validate() const;
};
```
- ده "السيناريو" كامل: حجم الديسك + مكان الـ head واتجاهه + الطلبات.
- `= 200` وغيرها: **default member initializers**، أي Workload جديد بيبدأ بالقيم دي.
- `hasArrivals()`: بيلف على الطلبات، لو أي واحد `arrival > 0` يرجع `true`. بنستخدمه عشان نطبع سطر Arrivals بس لو فيه أوقات وصول.
- `validate()`: بيرمي `std::invalid_argument` برسالة واضحة لو:
  - `cylinders < 2`
  - الـ head برا `0..last`
  - مفيش طلبات
  - أي طلب برا الديسك
  - أي arrival سالب

```cpp
struct SimulationOptions { bool countReturnJump = true; };
```
- ده الـ toggle بتاع قفزة C-SCAN/C-LOOK. `true` = تتحسب (زي Silberschatz).

### 8.2 `ScheduleResult.hpp` + `ScheduleResult.cpp` — نتيجة المحاكاة

```cpp
enum class MoveKind { Seek, Jump };
```
- `Seek` حركة عادية، `Jump` قفزة الرجوع في C-SCAN/C-LOOK (مابتخدمش حاجة في السكة).

```cpp
struct HeadMove {
    int from, to;
    Time startTime, endTime;
    MoveKind kind;
    bool counted = true;
    int distance() const { return from > to ? from - to : to - from; }
    int countedDistance() const { return counted ? distance() : 0; }
};
```
- كل حركة مستقيمة للـ head بتتسجل هنا: من فين لفين، بدأت إمتى وخلصت إمتى.
- `counted = false` بس في حالة قفزة واحنا قافلين الـ toggle.
- `distance()`: القيمة المطلقة للفرق (|from − to|).
- `countedDistance()`: المسافة لو محسوبة، وإلا صفر. **ده اللي بيتجمع في الـ total seek**.

```cpp
struct ServiceRecord { Request request; int order; Time completionTime; Time waitingTime; };
```
- لكل طلب اتخدم: ترتيبه (1 = الأول)، اتخدم إمتى، واستنى قد إيه.

```cpp
struct ScheduleResult {
    std::string policyName;
    int initialHead;
    std::vector<ServiceRecord> services;   // بترتيب الخدمة
    std::vector<HeadMove> moves;           // بترتيب الوقت
    long long totalSeekDistance() const;
    Time finishTime() const;
    std::vector<int> serviceOrderCylinders() const;
};
```
في `ScheduleResult.cpp`:
- `totalSeekDistance()`: `for` على كل move ويجمع `countedDistance()`.
- `finishTime()`: وقت آخر طلب اتخدم (أو 0 لو مفيش).
- `serviceOrderCylinders()`: يطلّع ليستة الـ cylinders بترتيب الخدمة (للطباعة زي `53 -> 65 -> 67 ...`). `reserve` بيحجز المساحة مرة واحدة عشان الأداء.

### 8.3 `SchedulingPolicy.hpp` — الـ interface (أهم فايل تصميمياً)

```cpp
struct HeadState { int position = 0; Direction direction = Direction::Up; };
```
- حالة الـ head اللحظية اللي الـ policy بتشوفها.

```cpp
struct Decision {
    enum class Kind { Seek, Jump };
    Kind kind = Kind::Seek;
    int target = 0;
    Direction directionAfter = Direction::Up;
    std::optional<int> committedRequestId;

    static Decision seekTo(int target, Direction after);
    static Decision serve(const Request& request, Direction after);
    static Decision jumpTo(int target, Direction after);
};
```
- ده **رد الـ policy** على سؤال "أروح فين؟".
- `target`: الـ cylinder.
- `directionAfter`: الاتجاه بعد ما يوصل (مثلاً SCAN لما يوصل الحافة بيقول اتجاهك بعد كده عكسي).
- `committedRequestId` نوعه `std::optional<int>`، يعني **يا فيه رقم يا مفيش**:
  - FCFS و SSTF بيختاروا **طلب معيّن** ويروحوله على طول ("committed")، فبيحطوا الـ id بتاعه.
  - SCAN/LOOK/... بيقولوا "امشي ناحية الـ cylinder ده" من غير التزام، فلو طلب جديد وصل في السكة، الـ simulator يقف ويسألهم تاني.
- الـ 3 **static factory functions** بيخلوا الكود مقروء: `Decision::seekTo(183, Up)` أوضح من `{Kind::Seek, 183, Up, nullopt}`.

```cpp
class SchedulingPolicy {
public:
    virtual ~SchedulingPolicy() = default;
    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
    virtual Decision decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const = 0;
};
```
- **abstract class** (فيها `= 0` يعني pure virtual): مينفعش تعمل منها object مباشرة؛ لازم class تورثها وتنفذ الـ functions.
- `virtual ~SchedulingPolicy() = default;` ← **virtual destructor** ضروري لأننا بنمسح الـ policies من خلال pointer للـ base class (`unique_ptr<SchedulingPolicy>`)، من غيره يبقى undefined behavior.
- `decide` بتتنادى **بس لما يكون فيه طلب واحد جاهز على الأقل**، والـ `ready` مترتبة بالوصول (يعني ترتيب FCFS).
- `const` في الآخر = الـ function مابتغيرش حالة الـ object. الـ policies عندنا **stateless** (مالهاش حالة) وده بيخليها سهلة وآمنة.

### 8.4 `Policies.hpp` — تعريف الست classes

كل واحدة بنفس الشكل:
```cpp
class SstfPolicy final : public SchedulingPolicy {
public:
    std::string name() const override { return "SSTF"; }
    std::string description() const override { return "Shortest Seek Time First: closest request next"; }
    Decision decide(...) const override;
};
```
- `final` = مفيش class تقدر تورث منها تاني.
- `override` = بنقول للـ compiler "أنا قاصد أعمل override لـ virtual function"، فلو غلطت في الاسم أو الـ parameters هيديك error.
- `using PolicyPtr = std::unique_ptr<SchedulingPolicy>;` ← pointer ذكي بيمسح الـ object لوحده.
- `makeAllPolicies()`, `makePolicy(name)`, `policyNames()` ← في `PolicyFactory.cpp`.

### 8.5 `src/core/policies/PolicyHelpers.hpp/.cpp` — helpers مشتركة

في `namespace disksim::detail` (يعني داخلية).

```cpp
bool isAhead(int cylinder, int position, Direction direction) {
    return direction == Direction::Up ? cylinder >= position : cylinder <= position;
}
```
- هل الـ cylinder ده **قدام** الـ head في اتجاه حركته؟ لاحظ `>=` و `<=`: **المكان الحالي نفسه يعتبر قدام**، فلو فيه طلب في نفس مكان الـ head بيتخدم فوراً.

```cpp
std::optional<int> nearestAhead(ready, position, direction)
```
- بيلف على كل الطلبات الجاهزة، يتجاهل اللي ورا، ويرجع **أقرب واحد قدام**. لو مفيش، يرجع `std::nullopt` (فاضي).
- دي أساس SCAN, C-SCAN, LOOK, C-LOOK كلهم.

```cpp
std::optional<int> farthestBehind(ready, position, direction)
```
- **أبعد طلب ورا** الـ head. لو رايح up = أصغر رقم. دي بتاعة C-LOOK (يقفز لأول طلب في الناحية التانية).

```cpp
Direction directionToward(int from, int to, Direction current)
```
- لو `to > from` → Up، لو أقل → Down، لو متساويين → سيب الاتجاه زي ما هو.

```cpp
int edgeInDirection(Direction direction, int cylinders)
```
- حافة الديسك في الاتجاه ده: Up → `cylinders−1`، Down → `0`.

### 8.6 الست خوارزميات — كل سطر

#### `FcfsPolicy.cpp`
```cpp
Decision FcfsPolicy::decide(const HeadState& head, const std::vector<Request>& ready, int /*cylinders*/) const {
    const Request& next = ready.front();
    return Decision::serve(next, detail::directionToward(head.position, next.cylinder, head.direction));
}
```
- `ready` مترتبة بالوصول أصلاً، فـ FCFS = **خد أول واحد** (`front()`).
- `Decision::serve` = روح للطلب ده بالذات (committed).
- `int /*cylinders*/` ← الـ parameter مش مستخدم، فشلنا اسمه في comment عشان الـ compiler مايدّيش warning.

#### `SstfPolicy.cpp`
```cpp
bool isBetterCandidate(const Request& candidate, const Request& best, const HeadState& head) {
    const int candidateDistance = std::abs(candidate.cylinder - head.position);
    const int bestDistance = std::abs(best.cylinder - head.position);
    if (candidateDistance != bestDistance) return candidateDistance < bestDistance;
    const bool candidateAhead = (candidate.cylinder - head.position) * stepOf(head.direction) > 0;
    const bool bestAhead = (best.cylinder - head.position) * stepOf(head.direction) > 0;
    return candidateAhead && !bestAhead;
}
```
- سطر 1-2: المسافة لكل واحد.
- سطر 3: لو مختلفين، الأقرب يكسب. **دي SSTF كلها.**
- الباقي = **قاعدة التعادل**: لو نفس المسافة، اللي قدامي في اتجاه حركتي يكسب. لو الاتنين قدام أو الاتنين ورا → نسيب `best` (اللي جه الأول في الترتيب).

```cpp
Decision SstfPolicy::decide(...) const {
    const Request* closest = &ready.front();
    for (const Request& request : ready) {
        if (isBetterCandidate(request, *closest, head)) closest = &request;
    }
    return Decision::serve(*closest, detail::directionToward(head.position, closest->cylinder, head.direction));
}
```
- linear search عادي: نبدأ بالأول، ونبدّل كل ما نلاقي أحسن. استخدمنا **pointer** عشان مانعملش copy للـ Request كل مرة.

#### `ScanPolicy.cpp`
```cpp
if (const auto next = detail::nearestAhead(ready, head.position, head.direction)) {
    return Decision::seekTo(*next, head.direction);
}
const int edge = detail::edgeInDirection(head.direction, cylinders);
return Decision::seekTo(edge, opposite(head.direction));
```
- `if (const auto next = ...)` ← **if with initializer**: بنعرّف `next` ونختبره في نفس السطر. الـ `optional` بيتحول لـ `true` لو فيه قيمة.
- **لو فيه طلب قدام**: روحله وكمّل في نفس الاتجاه.
- **لو مفيش**: روح للحافة، **واتجاهك بعدها عكسي**.
- لو إنت **أصلاً عند الحافة**: الـ target = مكانك، فالـ head مابيتحركش بس الاتجاه بيتقلب. ده "اللفة".

#### `CScanPolicy.cpp`
```cpp
if (const auto next = detail::nearestAhead(...)) return Decision::seekTo(*next, head.direction);
const int edge = detail::edgeInDirection(head.direction, cylinders);
if (head.position != edge) return Decision::seekTo(edge, head.direction);
const int startEdge = detail::edgeInDirection(opposite(head.direction), cylinders);
return Decision::jumpTo(startEdge, head.direction);
```
- طلب قدام؟ روحله.
- مفيش ولسه ماوصلتش الحافة؟ **روح الحافة** (من غير ما تعكس).
- وصلت الحافة؟ **اقفز** للحافة التانية (`jumpTo`) **واتجاهك يفضل زي ما هو** (عشان دايماً بيخدم في اتجاه واحد).

#### `LookPolicy.cpp`
```cpp
if (const auto next = detail::nearestAhead(...)) return Decision::seekTo(*next, head.direction);
return Decision::seekTo(head.position, opposite(head.direction));
```
- طلب قدام؟ روحله.
- مفيش؟ **اعكس في مكانك** (target = مكانك الحالي، مسافة صفر). مابيروحش الحافة، وده الفرق الوحيد عن SCAN.

#### `CLookPolicy.cpp`
```cpp
if (const auto next = detail::nearestAhead(...)) return Decision::seekTo(*next, head.direction);
const int restart = *detail::farthestBehind(ready, head.position, head.direction);
return Decision::jumpTo(restart, head.direction);
```
- طلب قدام؟ روحله.
- مفيش؟ **اقفز لأبعد طلب ورا** (أول طلب من الناحية التانية) وكمّل في نفس الاتجاه.
- الـ `*` قبل `farthestBehind` آمنة لأن: `ready` مش فاضي + مفيش حاجة قدام ⇒ أكيد فيه حاجة ورا.

### 8.7 `PolicyFactory.cpp` — مصنع الـ policies

```cpp
std::string normalize(const std::string& name)
```
- بيشيل أي حاجة مش حرف/رقم ويحوّل لـ uppercase: `"c-look"`, `"C_LOOK"`, `"clook"` كلهم يبقوا `"CLOOK"`. عشان المستخدم يكتب الاسم بأي شكل.
- `static_cast<unsigned char>(ch)` قبل `isalnum`/`toupper` ← ضروري لأن تمرير `char` سالب لهم undefined behavior.

```cpp
std::vector<PolicyPtr> makeAllPolicies()
```
- بيعمل الست objects بـ `std::make_unique` **بترتيب الكتاب**: FCFS, SSTF, SCAN, C-SCAN, LOOK, C-LOOK. الترتيب ده مهم لأن الـ ML بيستخدم الـ index كـ label (0 = FCFS ... 5 = C-LOOK).

```cpp
const std::vector<std::string>& policyNames() {
    static const std::vector<std::string> names = [] { ... }();
    return names;
}
```
- **static local variable** بتتحسب **مرة واحدة بس** أول ما الـ function تتنادى (وده thread-safe في C++11+).
- `[] { ... }()` ← lambda بنعرّفها وننفذها فوراً (IIFE) عشان نملا الـ vector.

```cpp
PolicyPtr makePolicy(const std::string& name)
```
- بيعمل الست ويرجّع اللي اسمه مطابق بعد الـ normalize، أو `nullptr` لو مش موجود. `std::move` عشان `unique_ptr` مينفعش يتنسخ، بس ينفع يتنقل.

### 8.8 `Simulator.hpp` + `Simulator.cpp` — المحرك (اشرحه كويس في المناقشة)

```cpp
class Simulator {
public:
    explicit Simulator(SimulationOptions options = {}) : options_(options) {}
    ScheduleResult run(const SchedulingPolicy& policy, const Workload& workload) const;
private:
    SimulationOptions options_;
};
```
- `explicit` = مايحصلش تحويل ضمني من `SimulationOptions` لـ `Simulator` بالغلط.
- `run` بتاخد **أي** policy (polymorphism): `const SchedulingPolicy&`.

```cpp
ScheduleResult Simulator::run(const SchedulingPolicy& policy, const Workload& workload) const {
    workload.validate();
    return Run(policy, workload, options_).execute();
}
```
- يتأكد إن الـ workload سليم، وبعدين يعمل object من class داخلية اسمها `Run` وينفذه.

#### الـ class الداخلية `Run` (في anonymous namespace = محدش يشوفها برا الفايل)
**ليه class منفصلة؟** عشان كل الحالة المتغيرة للتشغيلة الواحدة (الوقت، مكان الـ head، الـ queues، النتيجة) تبقى متجمعة، وكل خطوة تبقى method صغيرة. وكمان `Simulator::run` تفضل `const` وآمنة.

**الأعضاء (state)**:
```cpp
std::vector<Request> incoming_;  // كل الطلبات مترتبة بوقت الوصول
std::size_t nextArrival_ = 0;    // أول طلب في incoming_ لسه مادخلش
std::vector<Request> ready_;     // دخلوا ولسه ما اتخدموش (بترتيب الوصول)
HeadState head_;                 // مكان واتجاه الـ head
Time time_ = 0;                  // الساعة
ScheduleResult result_;          // النتيجة اللي بنبنيها
```

**الـ constructor**:
```cpp
std::stable_sort(incoming_.begin(), incoming_.end(),
                 [](const Request& a, const Request& b) { return a.arrival < b.arrival; });
```
- بنرتب بالوصول. `stable_sort` (مش `sort`) عشان الطلبات اللي ليها **نفس وقت الوصول تفضل بترتيب الـ id بتاعها** (اللي كتبته الأول يبقى الأول). ده اللي بيخلي FCFS صح.

**`execute()`**:
```cpp
const std::size_t maxSteps = 16 * (incoming_.size() + 4);
for (std::size_t step = 0; !finished(); ++step) {
    if (step > maxSteps) throw std::logic_error("policy ... made no progress");
    admitArrivals();
    if (ready_.empty()) { idleUntilNextArrival(); continue; }
    apply(policy_.decide(head_, ready_, workload_.cylinders));
}
return std::move(result_);
```
- `finished()` = عدد اللي اتخدموا == عدد الطلبات كلها.
- **`maxSteps` حارس أمان**: لو فيه bug في policy خلاها تلف في loop لا نهائي، البرنامج يرمي exception بدل ما يعلّق. الخوارزميات السليمة بتخلص أقل من كده بكتير.
- `std::move(result_)` = ننقل النتيجة بدل ما ننسخها (أسرع).

**`admitArrivals()`**:
```cpp
while (nextArrival_ < incoming_.size() && incoming_[nextArrival_].arrival <= time_)
    ready_.push_back(incoming_[nextArrival_++]);
```
- أي طلب وقته جه (`<= time_`) ينتقل من incoming لـ ready. `nextArrival_++` بيستخدم القيمة وبعدين يزودها.

**`idleUntilNextArrival()`**: `time_ = incoming_[nextArrival_].arrival;` ← الساعة تقفز لوقت الطلب الجاي (الـ head واقف مكانه).

**`apply(decision)`** — 3 حالات:
```cpp
if (decision.kind == Decision::Kind::Jump) {
    jumpTo(decision.target, decision.directionAfter);
    serveAllAtHead();
} else if (decision.committedRequestId) {
    moveTo(decision.target);
    head_.direction = decision.directionAfter;
    serveRequest(*decision.committedRequestId);
} else {
    sweepToward(decision);
}
```
1. **Jump** (C-SCAN/C-LOOK): اقفز واخدم أي طلب عند نقطة الهبوط.
2. **Committed** (FCFS/SSTF): روح للطلب واخدمه **هو بالذات** (حتى لو فيه طلب تاني في نفس الـ cylinder، هيتخدم في اللفة الجاية بمسافة صفر).
3. **Sweep** (SCAN/LOOK/...): الحالة الذكية.

**`sweepToward(decision)`** — ليه بنقف في النص؟
```cpp
const Time arrivalTime = time_ + std::abs(decision.target - head_.position);
if (moreArrivalsBefore(arrivalTime)) {
    const Time travel = incoming_[nextArrival_].arrival - time_;
    const int step = decision.target > head_.position ? +1 : -1;
    moveTo(head_.position + step * static_cast<int>(travel));
    return;
}
moveTo(decision.target);
head_.direction = decision.directionAfter;
serveAllAtHead();
```
- `arrivalTime` = إمتى هوصل للهدف.
- لو فيه طلب جديد هيوصل **قبل** ما أوصل: امشي لحد اللحظة دي بالظبط (`travel` خطوة) واقف، وارجع للـ loop. الـ loop هيعمل admit للطلب الجديد ويسأل الـ policy تاني.
- **مثال**: الـ head عند 50 رايح لـ 120 (LOOK). عند الوقت 10 وصل طلب عند 80. الـ head هيقف عند 60، والـ policy هتقول "أقرب حاجة قدامي دلوقتي 80"، فيخدمه في السكة. **ده اللي بيحصل في الواقع** في المصعد: لو حد داس على زرار في دور في السكة، المصعد بيقف.
- FCFS و SSTF مش بيعملوا كده لأنهم "committed" لطلب معيّن.

**`moveTo(target)`**:
```cpp
if (target == head_.position) return;
const Direction travel = target > head_.position ? Direction::Up : Direction::Down;
HeadMove move{head_.position, target, time_, time_, MoveKind::Seek, true};
time_ += move.distance();
move.endTime = time_;
result_.moves.push_back(move);
head_ = {target, travel};
```
- لو مفيش حركة، مانسجلش حاجة.
- الوقت يزيد بالمسافة (**1 cylinder = 1 وحدة زمن**).
- نسجّل الحركة، ونحدّث مكان الـ head واتجاهه.

**`jumpTo(target, directionAfter)`**:
```cpp
HeadMove move{head_.position, target, time_, time_, MoveKind::Jump, options_.countReturnJump};
time_ += move.countedDistance();
```
- `counted` = قيمة الـ toggle. لو مش محسوبة → `countedDistance() = 0` → **القفزة مابتاخدش وقت ولا مسافة**، بس بتتسجل عشان تبان في الرسمة.

**`serveAllAtHead()`**:
```cpp
auto atHead = [this](const Request& r) { return r.cylinder == head_.position; };
for (const Request& request : ready_) if (atHead(request)) record(request);
ready_.erase(std::remove_if(ready_.begin(), ready_.end(), atHead), ready_.end());
```
- يخدم **كل** الطلبات اللي عند الـ cylinder الحالي (بترتيب الوصول)، وبعدين يشيلهم من ready.
- `[this]` في الـ lambda = عشان تقدر تشوف `head_`.
- `erase(remove_if(...))` ← ده **erase-remove idiom** المشهور في C++ لمسح عناصر بشرط من vector.

**`serveRequest(id)`**: يدور على الطلب بالـ id بـ `std::find_if`، ولو مش موجود يرمي `logic_error` (يعني الـ policy فيها bug)، وإلا يسجله ويمسحه.

**`record(request)`**:
```cpp
const int order = static_cast<int>(result_.services.size()) + 1;
result_.services.push_back({request, order, time_, time_ - request.arrival});
```
- ترتيبه = عدد اللي اتخدموا + 1. وقت الخدمة = الساعة دلوقتي. **الانتظار = الساعة − وقت وصوله.**

### 8.9 `Metrics.hpp` + `Metrics.cpp`

```cpp
struct MetricsOptions {
    Time starvationThreshold = 0;
    Time thresholdFor(const Workload& w) const { return starvationThreshold > 0 ? starvationThreshold : 2LL * w.cylinders; }
};
```
- 0 = أوتوماتيك (2 × cylinders). `2LL` = الرقم 2 كـ `long long` عشان الضرب مايعملش overflow.

**`countReversals`**:
```cpp
int lastStep = 0;
for (const HeadMove& move : result.moves) {
    if (move.kind == MoveKind::Jump) { lastStep = 0; continue; }
    const int step = move.to > move.from ? +1 : -1;
    if (lastStep != 0 && step != lastStep) ++reversals;
    lastStep = step;
}
```
- لكل حركة، نشوف اتجاهها. لو مختلف عن اللي قبلها → reversal.
- **القفزات مش reversals**: C-SCAN/C-LOOK عمرهم ما بيخدموا وهما راجعين، فبنصفّر `lastStep` بعد القفزة. عشان كده C-SCAN و C-LOOK دايماً reversals = 0.

**`computeMetrics`**:
```cpp
for (const ServiceRecord& service : result.services) {
    const double wait = static_cast<double>(service.waitingTime);
    waitSum += wait;
    waitSquareSum += wait * wait;
    metrics.maxWait = std::max(metrics.maxWait, service.waitingTime);
    if (service.waitingTime > metrics.starvationThreshold) ++metrics.starvedCount;
}
metrics.averageSeek = totalSeek / n;
metrics.averageWait = waitSum / n;
const double variance = std::max(0.0, waitSquareSum / n - averageWait * averageWait);
metrics.waitStdDev = std::sqrt(variance);
metrics.fairnessIndex = waitSquareSum > 0.0 ? (waitSum * waitSum) / (n * waitSquareSum) : 1.0;
```
- لفة واحدة بنجمع فيها المجموع ومجموع المربعات والـ max والـ starved.
- **Variance = E[x²] − (E[x])²**. الـ `max(0.0, ...)` عشان أخطاء التقريب في الـ floating point ممكن تطلّع رقم سالب صغير جداً (−0.0000001) فالـ sqrt يبوظ.
- **Jain**: لو كل الـ waits = صفر (`waitSquareSum = 0`) نرجع 1.0 (الكل متساوي) بدل القسمة على صفر.

### 8.10 `Comparison.hpp` + `Comparison.cpp`

```cpp
struct PolicyOutcome { std::string policyName; ScheduleResult result; Metrics metrics; };
```
- نتيجة policy واحدة على workload واحد.

**`compareAllPolicies`**: لكل policy من `makeAllPolicies()` → `simulator.run` → `computeMetrics` → يحطهم في vector. **نفس الـ workload لكل الست** (ده متطلب "same queues" في الـ brief).

**`scoreOutcomes`**: أولاً بيلاقي أحسن seek وأحسن avg wait وأحسن max wait بين الست، وبعدين يحسب score لكل واحد حسب الـ objective (المعادلة في الجزء 4).
- `relativeToBest(value, best) = (value + 1) / (best + 1)`.
- `std::numeric_limits<double>::max()` = أكبر رقم ممكن، بنبدأ بيه عشان أي قيمة حقيقية تبقى أصغر.

**`bestOutcomeIndex`**:
```cpp
const bool clearlyBetter = scores[i] < scores[best] - kTolerance;
const bool tiedButFairer = std::abs(scores[i] - scores[best]) <= kTolerance &&
                           outcomes[i].metrics.maxWait < outcomes[best].metrics.maxWait;
if (clearlyBetter || tiedButFairer) best = i;
```
- `kTolerance = 1e-9`: لأن مقارنة الـ `double` بـ `==` خطر (0.1+0.2 ≠ 0.3 بالظبط). فبنعتبر الفرق الأصغر من 10⁻⁹ تعادل.
- لو متعادلين، الأقل في maxWait يكسب. لو لسه متعادلين، الـ index الأصغر يفضل (ترتيب الكتاب) لأننا مش بنبدّل.

**`isOptimal(outcomes, index, objective)`**: هل الـ policy دي score بتاعها = أحسن score (±tolerance)؟ دي اللي بتتعامل مع حالات زي SCAN == LOOK.


---

## 9. طبقة ml

كل حاجة هنا في `namespace disksim::ml`.

### 9.1 `Features.hpp` + `Features.cpp` — تحويل الـ queue لأرقام

```cpp
enum Feature : std::size_t { QueueLength, Spread, ..., ArrivalSpread, kFeatureCount };
using FeatureVector = std::array<double, kFeatureCount>;
```
- هنا استخدمنا `enum` عادي (مش `enum class`) **عن قصد**، عشان نقدر نكتب `features[Spread]` على طول كـ index.
- `kFeatureCount` آخر عنصر = 10، وده عدد الـ features تلقائياً. لو زودت feature قبله العدد يزيد لوحده.
- `std::array<double, 10>` = array ثابتة الحجم (أسرع وأأمن من `vector` لما الحجم معروف).

**الـ 10 features** (`diskSize` = آخر cylinder، يعني 199 في مثال الكتاب):

| # | Feature | بيتحسب إزاي | ليه مهم | قيمته في مثال الكتاب |
|---|---|---|---|---|
| 0 | `queue_length` | عدد الطلبات | الـ brief طلبه | 8 |
| 1 | `spread` | (max − min) / diskSize | الطلبات مغطية قد إيه من الديسك (الـ brief طلبه) | 0.849 |
| 2 | `clustering` | coefficient of variation للمسافات بين الطلبات بعد ترتيبها = sd/mean | عالي = الطلبات متجمعة في مجموعات (locality) | 0.744 |
| 3 | `order_locality` | متوسط المسافة بين كل طلب واللي بعده **بترتيب الوصول** / diskSize | ده تقريباً تكلفة FCFS، لو صغير يبقى FCFS كويس | 0.402 |
| 4 | `monotonicity` | نسبة الخطوات المتتالية (بترتيب الوصول) اللي في نفس اتجاه الـ head | عالي = الطلبات جاية متسابة بالترتيب (sequential) | 0.571 |
| 5 | `head_position` | head / diskSize | الـ head فين في الديسك | 0.266 |
| 6 | `ahead_fraction` | نسبة الطلبات اللي قدام الـ head | لو معظمهم ورا، اللي بيكمل في نفس الاتجاه هيخسر | 0.75 |
| 7 | `head_in_range` | مكان الـ head جوه [min, max] الطلبات، من ناحية اتجاهه | | 0.231 |
| 8 | `edge_gap_ahead` | المسافة من آخر طلب قدام لحد حافة الديسك / diskSize | ده بالظبط المشوار الزيادة اللي SCAN بيدفعه مقارنة بـ LOOK | 0.080 |
| 9 | `arrival_spread` | آخر وقت وصول / diskSize | 0 = الكل موجود من الأول | 0 |

**الـ helpers جوه الفايل**:
- `mean`, `standardDeviation`: إحصاء عادي.
- `cylindersInArrivalOrder`: نسخة من الطلبات مترتبة بالوصول (`stable_sort`) ونطلّع الـ cylinders بس.
- `clustering(sorted)`: بياخد الـ vector **بالقيمة (copy)** عشان يرتبه من غير ما يبوظ الأصلي، يحسب الفروق، ويرجع sd/mean.
- `orderLocality`: يبدأ من مكان الـ head ويجمع |الفرق| بين كل طلب واللي قبله.
- `monotonicity`: `(ordered[i] − ordered[i−1]) × stepOf(direction) >= 0` يعني الخطوة في نفس الاتجاه.

**`extractFeatures`**:
- `const auto [minIt, maxIt] = std::minmax_element(...)` ← **structured binding** (C++17): الـ function بترجع pair، وبنفكها لاتنين متغيرات في سطر واحد.
- `headInRange`: لو كل الطلبات في نفس الـ cylinder (`high == low`) نحط 0.5 عشان مانقسمش على صفر. وبنعمل `clamp` بين −1 و 2 عشان القيم المتطرفة ماتبوظش المسافات.

### 9.2 `KnnClassifier.hpp` + `KnnClassifier.cpp` — الموديل

#### `Standardizer`
```cpp
void Standardizer::fit(const std::vector<FeatureVector>& samples) {
    for (std::size_t f = 0; f < kFeatureCount; ++f) {
        mean_[f] = sum / n;
        const double deviation = std::sqrt(squares / n);
        scale_[f] = deviation > kEpsilon ? deviation : 1.0;
    }
}
FeatureVector Standardizer::transform(const FeatureVector& raw) const {
    scaled[f] = (raw[f] - mean_[f]) / scale_[f];
}
```
- `fit`: يتعلم المتوسط والانحراف المعياري لكل feature **من بيانات التدريب بس**.
- `transform`: **z-score**: `z = (x − mean) / sd`. بعدها كل feature متوسطه 0 وانحرافه 1.
- لو feature ثابت (sd ≈ 0)، نقسم على 1 بدل صفر.
- **ليه مهم؟** من غيره `queue_length` (من 5 لـ 40) هيكون مسيطر تماماً على المسافة، و`spread` (من 0 لـ 1) مالوش أي تأثير.

#### `KnnClassifier::fit`
```cpp
if (samples.size() != labels.size()) throw std::invalid_argument(...);
if (samples.empty()) throw std::invalid_argument(...);
classCount_ = classCount;
labels_ = labels;
scaler_.fit(samples);
for (const FeatureVector& sample : samples) samples_.push_back(scaler_.transform(sample));
```
- يتأكد من المدخلات، يتعلم الـ scaling، ويحفظ كل الأمثلة **بعد** الـ scaling. ده كل الـ "training" في k-NN.

#### `KnnClassifier::predict` — سطر سطر
```cpp
if (!isTrained()) throw std::logic_error("k-NN classifier used before training");
const FeatureVector query = scaler_.transform(sample);
```
- نعمل scaling للـ query **بنفس** المتوسطات والانحرافات بتاعة التدريب.

```cpp
for (std::size_t i = 0; i < samples_.size(); ++i) all.push_back({i, euclidean(query, samples_[i]), labels_[i]});
```
- نحسب المسافة بين الـ query وكل مثال: `sqrt( Σ (a_i − b_i)² )`.

```cpp
const std::size_t k = std::min<std::size_t>(static_cast<std::size_t>(k_), all.size());
std::partial_sort(all.begin(), all.begin() + k, all.end(), [](a, b) { return a.distance < b.distance; });
```
- `partial_sort` بيرتب **أول k بس** (أسرع من ترتيب الـ 2250 كلهم). `min` عشان لو k أكبر من عدد الأمثلة.

```cpp
for (const Neighbor& neighbor : prediction.neighbors) {
    const double weight = 1.0 / (neighbor.distance + kEpsilon);
    prediction.votes[neighbor.label] += weight;
    totalVotes += weight;
}
```
- **weighted voting**: الجار الأقرب صوته أكبر. الـ `kEpsilon` (10⁻⁹) عشان لو المسافة = 0 (نفس المثال بالظبط) مانقسمش على صفر.

```cpp
int winner = prediction.neighbors.front().label;
for (int label = 0; label < classCount_; ++label)
    if (votes[label] > votes[winner]) winner = label;
prediction.confidence = votes[winner] / totalVotes;
```
- نبدأ بـ label أقرب جار (فلو حصل تعادل تام، الأقرب يكسب)، وبعدين ناخد أعلى أصوات.
- الـ confidence = نسبة أصوات الكسبان.

### 9.3 `Dataset.hpp` + `Dataset.cpp` — توليد الداتا والـ labels

```cpp
enum class Pattern { Uniform, Clustered, Sequential, EdgeHeavy, NearHead, kPatternCount };
```

```cpp
struct GeneratorConfig {
    unsigned seed = 2026;
    int minRequests = 5, maxRequests = 40;
    double arrivalProbability = 0.3;
    static GeneratorConfig withSeed(unsigned seed);
};
```
- `arrivalProbability = 0.3` يعني 30% من الـ workloads طلباتها بتوصل على مراحل، والباقي كلها موجودة من الأول.
- `withSeed` بدل `GeneratorConfig{seed}` عشان g++ بيدّي warning لما تملا جزء من الـ fields بس.

#### الأرقام العشوائية — ليه كتبناها بإيدينا؟ (سؤال مناقشة حلو)
- `std::mt19937` (Mersenne Twister) **مخرجاته متحددة في الـ standard**، يعني نفس الـ seed يدّي نفس الأرقام على أي compiler.
- لكن `std::uniform_int_distribution` و `std::normal_distribution` و `std::shuffle` **مش متحددين**؛ كل compiler (MSVC, g++, clang) ممكن يطلّع أرقام مختلفة.
- عشان الداتا تبقى **هي هي** على Windows و Linux، كتبنا التوزيعات بنفسنا:
  - `randomInt(low, high)` = `low + rng() % range`.
  - `randomReal(low, high)` = `low + (high − low) × rng()/2³²` → رقم في [low, high).
  - `randomNormal` = **Box-Muller transform**: `mean + sd × sqrt(−2 ln u1) × cos(2π u2)`. استخدمنا `1 − randomReal` عشان u1 ميبقاش صفر (log(0) = −∞).
  - `randomExponential(mean)` = `−mean × ln(1 − u)` (inverse transform).
- `clampCylinder`: يقرّب للأقرب ويحصر القيمة بين 0 و last.

#### `cylindersFor(pattern, ...)` — الخمس أشكال
| Pattern | بيتولد إزاي | بيمثل إيه في الواقع |
|---|---|---|
| `Uniform` | أرقام عشوائية متساوية على كل الديسك | حمل عام |
| `Clustered` | 1-3 مراكز عشوائية، والطلبات normal حوالين المراكز (انتشار 1-5% من الديسك) | ملفات في أماكن معينة |
| `Sequential` | عشوائي → `sort` → أحياناً `reverse` → شوية swaps (10%) | قراءة ملف block ورا block |
| `EdgeHeavy` | نص الطلبات في أول 10% ونصها في آخر 10% | أصعب حالة لـ SCAN |
| `NearHead` | normal حوالين مكان الـ head | locality عالية |

- ملاحظة في Sequential: `first` و `second` اتحسبوا في سطرين منفصلين، لأن ترتيب تنفيذ الـ arguments في `std::swap(result[randomInt()], result[randomInt()])` **مش محدد في C++**، وكل compiler ممكن ينفّذهم بترتيب مختلف فتطلع داتا مختلفة.

#### `arrivalTimes(count, cylinders)`
- 70% من المرات: كله صفر.
- 30%: الطلب الأول عند 0 والباقي بفواصل **exponential** (زي Poisson process، وده النموذج الكلاسيكي لوصول الطلبات في الـ OS).

#### `generate(pattern)`
- حجم الديسك عشوائي من {200, 500, 1000, 2000, 5000}، الـ head واتجاهه عشوائي، عدد الطلبات من 5 لـ 40، وبعدين الـ cylinders والـ arrivals.

#### `labelWorkload(workload, config)` — **هنا الـ ML بيتعلم من المحاكاة**
```cpp
const std::vector<PolicyOutcome> outcomes = compareAllPolicies(workload, simulator, config.metrics);
sample.features = extractFeatures(workload);
sample.label = bestOutcomeIndex(outcomes, config.objective);
sample.scores = scoreOutcomes(outcomes, config.objective);
```
- الـ label = الـ policy اللي كسبت **فعلاً** بالمحاكاة. وبنحفظ الـ scores كلها عشان نعرف بعدين لو الموديل اختار حاجة متعادلة مع الأحسن.

#### `buildDataset` و `saveDatasetCsv`
- `buildDataset`: يولّد `count` workload ويعمل لكل واحد label.
- `saveDatasetCsv`: يكتب الداتا في CSV (الـ features + الـ pattern + الـ label + score كل policy). ده اللي بيطلع في `results/knn_dataset.csv`.

### 9.4 `Evaluation.hpp` + `Evaluation.cpp` — تقييم أمين

**`shuffle`** = Fisher-Yates مكتوب بإيدينا على `mt19937` (نفس سبب الـ portability):
```cpp
for (std::size_t i = items.size(); i > 1; --i) {
    const std::size_t j = rng() % i;
    std::swap(items[i - 1], items[j]);
}
```

**`splitDataset`**: يعمل vector فيه 0,1,2,...,n−1 (`std::iota`)، يلخبطه، وأول 25% يبقوا test والباقي train.

**`selectK`** — 5-fold cross-validation:
```cpp
for (const int k : candidates) {
    for (int fold = 0; fold < folds; ++fold) {
        // العنصر i يروح validate لو i % 5 == fold، وإلا fit
        KnnClassifier model(k);
        fitModel(model, fit);
        rateSum += optimalRateOn(model, validate);
    }
    rate = rateSum / folds;
    if (rate > bestRate + kTolerance) { bestRate = rate; bestK = k; }
}
```
- لكل k، بنقسم الـ train لـ 5 أجزاء، وكل مرة ندرب على 4 ونختبر على الخامس، وناخد المتوسط.
- **الـ test set مالوش دعوة خالص باختيار k**. ده مهم عشان التقييم يبقى أمين (مفيش data leakage).
- لو تعادل، **الـ k الأصغر يكسب** (لأنه أول واحد واحنا بنقارن بـ `>` مش `>=`).

**`isOptimalChoice(sample, label)`**: هل score الـ policy دي ≤ أحسن score + tolerance؟

**`evaluate`**:
- يدرّب على الـ train كله بالـ k المختار.
- لكل sample في الـ test: يتنبأ، ويزود `correct` لو مطابق، و`optimal` لو بنفس الكفاءة، ويجمع الـ regret = `(score المختار − الأحسن) / الأحسن × 100`، ويحدّث الـ **confusion matrix** `[الأحسن الحقيقي][المتنبأ بيه]`.
- **Baselines**: لكل policy، كام مرة كانت optimal لو استخدمناها دايماً.

### 9.5 `Recommender.hpp` + `Recommender.cpp` — الـ ML كـ object واحد

```cpp
struct RecommenderConfig {
    int sampleCount = 3000;
    double testFraction = 0.25;
    int k = 0;                                     // 0 = اختار بالـ CV
    std::vector<int> kCandidates = {1, 3, 5, 7, 9, 11, 15, 21};
    int folds = 5;
    GeneratorConfig generator;
    LabelingConfig labeling;
};
```
- الـ k كلها أرقام فردية عشان مع صوتين متساويين يبقى أقل احتمال تعادل.

**`train()`**:
```cpp
dataset_ = buildDataset(...);
splitDataset(dataset_, testFraction, seed, train_, test_);
const int k = config_.k > 0 ? config_.k : selectK(train_, ...);
model_.setK(k);
report_ = evaluate(model_, train_, test_);
```
- الـ pipeline كله في 5 سطور.

**`recommend(workload)`**: يطلّع الـ features، يتنبأ، ويرجّع اسم الـ policy والـ confidence. **مابيشغلش المحاكاة.**

**`verify(workload, recommendation)`**: **بيشغل الست policies فعلاً** ويقارن:
- `exactMatch`: نفس الـ policy؟
- `optimal`: بنفس الكفاءة؟
- `regretPercent`: الفرق بالمية.
- ده متطلب الـ brief: "show the recommendation separately and check whether it matches the measured best".

---

## 10. طبقة io

في `namespace disksim::io`. **مفيش أي منطق محاكاة هنا**؛ بس قراءة وكتابة وعرض.

### 10.1 `WorkloadFile.hpp` + `WorkloadFile.cpp` — فايلات الـ workload

**الصيغة**:
```
# comment
name       textbook
cylinders  200
head       53
direction  up
requests   98 183 37 122 14 124 65 67
arrivals   0 0 0 0 0 0 0 0      ← اختياري
```

**الـ helpers**:
- `toLower`: يحوّل لـ lowercase (عشان `HEAD` و `head` نفس الحاجة).
- `stripComment`: يقطع أي حاجة بعد `#`.
- `trim`: يشيل المسافات من الأول والآخر.
- `toInt`: يتأكد إن الرقم في حدود `int` (±2 مليار) قبل التحويل. `2'000'000'000LL` ← الـ `'` فاصل أرقام في C++14 للقراءة بس.
- `parseSingleInt`: لازم يكون رقم واحد بالظبط.

**`parseNumberList("98, 183 37")`**:
```cpp
std::replace(cleaned.begin(), cleaned.end(), ',', ' ');   // الفواصل تبقى مسافات
while (in >> token) {
    value = std::stoll(token, &used);
    if (used != token.size()) throw std::invalid_argument("'" + token + "' is not a whole number");
}
```
- `stoll` بيحوّل النص لرقم، و`used` = كام حرف اتحوّل. لو `"12abc"`، الـ used = 2 ≠ 5 → خطأ. ده بيمنع إن `"12abc"` يتقري 12 بالغلط.

**`parseDirection`**: بيقبل `up/u/+/right/high` و `down/d/-/left/low`.

**`makeRequests(cylinders, arrivals)`**: يبني الطلبات بـ ids من 1، ولو الـ arrivals فاضية كله صفر، ولو عددها مختلف يرمي خطأ.

**`loadWorkload(path)`**:
- يقرا سطر سطر، يشيل الـ comment والمسافات، أول كلمة = key والباقي = value.
- لو key مش معروف → خطأ.
- **رسائل الخطأ فيها اسم الفايل ورقم السطر**: `data/x.txt:5: 'abc' is not a whole number`. ده بيتعمل بإننا بنمسك `invalid_argument` ونرمي `runtime_error` برسالة أوضح.
- في الآخر `makeRequests` و `validate`.

**`saveWorkload`**: العكس؛ يكتب الفايل بنفس الصيغة (سطر الـ arrivals بس لو فيه أوقات وصول).

### 10.2 `TextTable.hpp` + `TextTable.cpp` — جداول الكونسول
```cpp
TextTable table({"Policy", "Total seek", ...});
table.addRow({...});
table.print(std::cout);
```
- `print`: أولاً يحسب أعرض خلية في كل عمود، وبعدين يطبع: العمود الأول **شمال** (أسماء)، والباقي **يمين** (أرقام). `std::setw` بيحدد العرض.
- `formatNumber(value, decimals)`: `std::fixed << std::setprecision(decimals)` → عدد ثابت من العلامات العشرية (مثلاً 392.25).

### 10.3 `ConsoleView.hpp` + `ConsoleView.cpp` — الطباعة

- **`printWorkload`**: يطبع اسم الـ workload والديسك والـ head والطلبات (والـ arrivals لو موجودة).
- **`printSchedule`**: سطر ترتيب الخدمة (`53 -> 65 -> ...`) + جدول (Order, Request, Cylinder, Arrival, Served at, Waiting) + بلوك المقاييس.
- **`printComparison`**: جدول الست policies بكل المقاييس والـ score، ويكتب `<== BEST` جنب الأحسن و `(tie)` جنب أي واحد متعادل معاه.

**`HeadChart` — رسمة حركة الـ head (متطلب "show disk-head movement")**:
```
      time   cyl   0                                                         199
         0    53  |               o                                            | start
        12    65  |               ---o                                         | served #7
```
- كل سطر = حركة. الوقت بيزيد لتحت زي رسومات الكتاب.
- `column(cylinder) = cylinder × (width − 1) / lastCylinder` ← بيحوّل رقم الـ cylinder لعمود في الشاشة (مثلاً 60 عمود). استخدمنا `long long` في الضرب عشان 5000 × 199 مايعملش overflow.
- الرموز: `-` seek، `~` قفزة محسوبة، `.` قفزة مش محسوبة، `o` مكان وقوف الـ head.
- `servedAtEndOf`: يكتب أرقام الطلبات اللي اتخدمت عند نهاية الحركة دي (`served #3 #5`).
- `axisLabels`: يحط `0` فوق أول عمود ورقم آخر cylinder ينتهي فوق آخر عمود.

### 10.4 `Export.hpp` + `Export.cpp` — CSV و SVG

- `exportComparisonCsv` → `comparison.csv`: سطر لكل policy بكل المقاييس + ترتيب الخدمة.
- `exportHeadPathsCsv` → `head_paths.csv`: سطر لكل حركة (from, to, start, end, kind, counted).
- `exportServicesCsv` → `services.csv`: سطر لكل طلب اتخدم.
- `exportHeadChartSvg` → `fcfs.svg`, `sstf.svg`... رسمة vector تتفتح في أي browser.
  - `SvgCanvas`: class صغيرة بتحوّل (cylinder, time) لـ (x, y) بكسل: `x = left + plotWidth × cylinder / lastCylinder`.
  - الخطوط الزرقاء = seek، الرمادي المتقطع = jump، الدواير الحمرا = طلبات اتخدمت، الخضرا = البداية.
  - القفزة المش محسوبة بتترسم أفقية (نفس الوقت) عشان واخدة صفر وقت.
- `exportAll`: يعمل الفولدر (`std::filesystem::create_directories`) ويكتب الكل ويرجّع ليستة الفايلات.
- `fileNameFor("C-SCAN")` → `"c-scan"`.

### 10.5 `MlView.hpp` + `MlView.cpp` — عرض نتايج الـ ML
- **`printEvaluation`**: الإعدادات، جدول الـ cross-validation (والـ k المختار عليه `<== chosen`)، نتايج الـ test، جدول الـ baselines، والـ confusion matrix.
- **`printRecommendation`**: الـ features بتاعة الـ queue، أقرب k workloads من التدريب (المسافة، الـ pattern، الـ policy الأحسن فيهم)، وفي الآخر `>>> ML RECOMMENDATION: LOOK (vote share 85%)`. **مابيطبعش النتيجة الحقيقية** عشان الـ recommendation تبان "لوحدها" زي ما الـ brief طالب.
- **`printVerification`**: المقارنة بالمحاكاة، وآخر سطر بيأكد: "The classical simulation decides; the recommendation is only a hint."
- `for (const auto& [k, rate] : report.crossValidation)` ← structured binding تاني، بيفك الـ pair.


---

## 11. طبقة app و main

في `namespace disksim::app`.

### 11.1 `Prompt.hpp` + `Prompt.cpp` — إدخال آمن
**الهدف**: المستخدم لو كتب حاجة غلط، البرنامج **مايقعش**؛ يقوله "اكتب تاني".

```cpp
class EndOfInput : public std::runtime_error { ... };
```
- exception خاص بيترمي لما الـ input يخلص (Ctrl+Z في Windows، Ctrl+D في Linux، أو pipe اتقفل). المنيو بيمسكه ويقفل بهدوء بـ "Goodbye" بدل ما يلف للأبد.

- `line(question)`: يطبع السؤال، `std::flush` عشان يظهر فوراً، يقرا سطر (`getline`)، ويعمل trim.
- `integer(question, min, max)`: يفضل يسأل لحد ما ييجي رقم صحيح في الحدود.
- `integerOr(question, min, max, default)`: نفس الكلام بس **Enter فاضي = القيمة الافتراضية** (بتظهر بين `[ ]`).
- `yesNo`: يقبل أي حاجة تبدأ بـ y أو n.
- `parseInt`: `stoi` + يتأكد إن النص كله اتحوّل (زي `parseNumberList`).

### 11.2 `Settings.hpp`
```cpp
struct AppSettings {
    SimulationOptions simulation;     // القفزة محسوبة؟
    MetricsOptions metrics;           // الـ starvation threshold
    Objective objective = Objective::Balanced;
    int knnK = 0;                     // 0 = CV
    int trainingSamples = 3000;
    unsigned seed = 2026;
    int chartWidth = 60;
    std::string dataDirectory = "data";
    std::string exportDirectory = "results";
    ml::RecommenderConfig recommenderConfig() const;
};
```
- كل الإعدادات في مكان واحد. `recommenderConfig()` بتحوّلها لإعدادات الـ ML.

### 11.3 `Screens.hpp` + `Screens.cpp` — شاشات مشتركة
- `printTitle`: عنوان بين خطين `====`.
- `printSection`: عنوان فرعي `--- ... ---`.
- `showPolicyRun`: يشغّل policy واحدة ويطبع الـ schedule والمقاييس والرسمة.
- `showComparison`: يشغّل الست ويطبع الجدول.
- `listWorkloadFiles`: يلف على فولدر الـ data ويجيب فايلات `.txt` مترتبة. `std::error_code` عشان لو الفولدر مش موجود مايرميش exception.
- **ليه منفصلين؟** عشان المنيو التفاعلي والـ `--demo` الاتنين بيستخدموهم (مفيش كود متكرر = **DRY**).

### 11.4 `Application.hpp` + `Application.cpp` — المنيو التفاعلي

```cpp
enum MenuChoice { Exit = 0, EnterWorkload, LoadWorkload, GenerateWorkload, RunOnePolicy,
                  CompareAll, RecommendPolicy, TrainAndEvaluate, ExportResults, EditSettings };
```
- أسماء للأرقام بدل الأرقام السحرية (magic numbers). `EnterWorkload = 1` تلقائياً وهكذا.

**`defaultWorkload()`**: مثال الكتاب، عشان كل خيار في المنيو يشتغل على طول من غير ما تدخّل حاجة.

**الـ constructor**:
```cpp
generator_(ml::GeneratorConfig::withSeed(settings_.seed + 1))
```
- seed مختلف (+1) عن بتاع التدريب، عشان الـ workloads اللي بتولّدها من المنيو تبقى جديدة.

**`run()`**:
```cpp
try {
    while (true) {
        showMainMenu();
        const int choice = prompt_.integer("  Choose an option: ", Exit, EditSettings);
        try {
            if (!handleChoice(choice)) break;
        } catch (const EndOfInput&) {
            throw;
        } catch (const std::exception& error) {
            out_ << "\n  Error: " << error.what() << '\n';
        }
    }
} catch (const EndOfInput&) { out_ << '\n'; }
out_ << "  Goodbye.\n";
```
- **try جوه try**: أي خطأ عادي (فايل مش موجود مثلاً) يطبع رسالة ويرجع للمنيو. بس `EndOfInput` بيتعمله `throw;` (rethrow) عشان يطلع برا الـ loop خالص.

**خيارات المنيو**:
| # | Function | بتعمل إيه |
|---|---|---|
| 1 | `enterWorkload` | تدخّل الديسك والـ head والاتجاه والطلبات والـ arrivals بإيدك. لو فيه غلط بيقولك ويسألك تاني |
| 2 | `loadWorkload` | يعرض فايلات `data/` وتختار رقم أو تكتب path |
| 3 | `generateWorkload` | يولّد workload عشوائي من pattern تختاره |
| 4 | `runOnePolicy` | تختار خوارزمية → جدول الخدمة + المقاييس + الرسمة |
| 5 | `compareAll` | الست على نفس الـ workload + (اختياري) رسمة كل واحدة |
| 6 | `recommendPolicy` | الـ ML يرشّح → تدوس Enter → يتأكد بالمحاكاة |
| 7 | `trainAndEvaluate` | يدرّب من جديد ويعرض التقييم الكامل |
| 8 | `exportResults` | CSV + SVG + نسخة من الـ workload في `results/<name>/` |
| 9 | `editSettings` | منيو فرعي للإعدادات |
| 0 | — | خروج |

**`trainedRecommender()` — lazy training**:
```cpp
if (!recommender_) {
    recommender_ = std::make_unique<ml::PolicyRecommender>(settings_.recommenderConfig());
    const ml::EvaluationReport report = recommender_->train();
    ...
}
return *recommender_;
```
- الموديل **مابيتدربش غير أول مرة تحتاجه** (لأن التدريب بياخد شوية وقت). `std::chrono::steady_clock` بيقيس الوقت.
- **`invalidateModel()`** = `recommender_.reset()`. أي تغيير في إعداد بيأثر على الـ labels (القفزة، الـ objective، الـ threshold، k، العدد، الـ seed) بيمسح الموديل، فيتدرب من جديد المرة الجاية. ماعدا عرض الرسمة (مالوش علاقة بالـ ML).

### 11.5 `Commands.hpp` + `Commands.cpp` — الأوامر غير التفاعلية

**`runDemo`** — بيمشي على متطلبات الـ brief بالترتيب (ده اللي تعرضه في المناقشة):
1. **PART 1**: الست خوارزميات على مثال الكتاب، كل واحدة بجدولها ورسمتها.
2. **PART 2**: الست على **نفس** الـ queues لكل workload في `data/` (6 workloads).
3. **PART 3**: starvation و fairness على `starvation_sstf.txt`، وجدول بيتابع **الطلب #1** (البعيد عند 190) في كل policy.
4. **PART 4**: الفرق بين حساب القفزة وعدمه لـ C-SCAN و C-LOOK.
5. **PART 5**: الـ ML: تدريب وتقييم، ثم recommendation لكل workload والتحقق منها، ثم **10 workloads جديدة خالص** (seed + 999، عمر الموديل ما شافها)، وجدول ملخص.
6. لو `--export`: يكتب كل الـ CSV/SVG + `knn_dataset.csv`, `ml_evaluation.csv`, `ml_recommendations.csv`.

- `kDemoFiles`: ليستة الفايلات بالترتيب. لو فولدر الـ data مش موجود، بيستخدم `defaultWorkload()` عشان الـ demo مايقعش.
- `showReturnJumpConvention`: بيشغّل C-SCAN و C-LOOK مرتين بـ `SimulationOptions{true}` و `{false}`.

**`runCompareFile`**: `--file X` → يقارن الست. `--file X --policy P` → policy واحدة بس.

**`runEvaluation`**: `--evaluate` → تدريب وتقييم بس.

### 11.6 `CommandLine.hpp` + `CommandLine.cpp`

```cpp
struct CommandLine {
    enum class Mode { Interactive, Demo, Compare, Evaluate, Help };
    Mode mode = Mode::Interactive;
    std::string workloadFile, policy;
    bool exportFiles = false;
    AppSettings settings;
};
```

**`parseCommandLine`**:
```cpp
const std::vector<std::string> args(argv + 1, argv + argc);
for (std::size_t i = 0; i < args.size(); ++i) {
    auto value = [&]() -> const std::string& {
        if (i + 1 >= args.size()) throw std::invalid_argument(option + " needs a value");
        return args[++i];
    };
    ...
}
```
- `argv + 1`: بنتخطى `argv[0]` (اسم البرنامج نفسه).
- الـ lambda `value()`: لما option محتاج قيمة (زي `--k 7`) بتاخد اللي بعده وتزود `i`. `[&]` = بتشوف `i` و `args` بالـ reference عشان تقدر تعدّل `i`.
- `--export` قيمته **اختيارية**: `args[i + 1].rfind("--", 0) != 0` يعني "الكلمة اللي بعده مش بتبدأ بـ `--`" → يبقى دي اسم فولدر.
- `toInt`: يتأكد إن الرقم صحيح وفي الحدود، وإلا رسالة واضحة.
- `--policy` لوحده من غير `--file` → خطأ.

**`resolveDataDirectory`**: لو شغّلت `bin\disksim.exe` من فولدر تاني، `data` مش هتتلاقى. فبيجرّب: الـ path زي ما هو → جنب البرنامج → فولدر فوق البرنامج (`bin/../data`). `lexically_normal()` بيشيل الـ `..` من الـ path.

### 11.7 `src/main.cpp` — نقطة البداية
```cpp
int main(int argc, char* argv[]) {
    try {
        CommandLine command = parseCommandLine(argc, argv);
        command.settings.dataDirectory = resolveDataDirectory(command.settings.dataDirectory, argv[0]);
        switch (command.mode) {
            case Help:        std::cout << usage(); return 0;
            case Demo:        return runDemo(...);
            case Compare:     return runCompareFile(...);
            case Evaluate:    return runEvaluation(...);
            case Interactive: return Application(command.settings, std::cin, std::cout).run();
        }
    } catch (const std::invalid_argument& error) {
        std::cerr << "error: " << error.what() << "\n\n" << usage();
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
```
- **exit codes**: `0` نجاح، `1` خطأ وقت التشغيل (فايل مش موجود مثلاً)، `2` arguments غلط (وبيطبع الـ usage كمان). ده العُرف في برامج Linux.
- الخطأ بيتطبع على `std::cerr` (مش `cout`) عشان لو عملت redirect للـ output لفايل، الأخطاء تفضل ظاهرة.
- `Application` بتاخد `std::cin` و `std::cout` كـ parameters (مش بتستخدمهم مباشرة) عشان نقدر نختبرها بـ input متجهز (pipe).

---

## 12. الاختبارات tests

### 12.1 `TestFramework.hpp` — framework صغير معمول بإيدينا (من غير Google Test)

```cpp
struct TestCase { std::string name; std::function<void()> body; };
inline std::vector<TestCase>& registry() { static std::vector<TestCase> tests; return tests; }
```
- `registry()` = ليستة كل الـ tests. static جوه function عشان نضمن إنها تتعمل قبل ما أي test يتسجل (بيحل مشكلة اسمها **static initialization order fiasco**).

```cpp
#define TEST(name)                                                    \
    static void TEST_CONCAT(test_fn_, __LINE__)();                    \
    static const testing::Registrar TEST_CONCAT(test_reg_, __LINE__)(name, TEST_CONCAT(test_fn_, __LINE__)); \
    static void TEST_CONCAT(test_fn_, __LINE__)()
```
**ده بيعمل إيه بالظبط؟** لما تكتب:
```cpp
TEST("SSTF textbook: 236 cylinders") { ... }
```
الـ preprocessor بيحوّله لـ (لو السطر 62):
```cpp
static void test_fn_62();                                         // 1. تعريف مسبق لـ function
static const testing::Registrar test_reg_62("SSTF...", test_fn_62); // 2. object بيسجل الـ function
static void test_fn_62() { ... }                                  // 3. جسم الـ test
```
- الـ `Registrar` object بيتعمل **قبل `main`** (لأنه global static)، والـ constructor بتاعه بيضيف الـ test للـ registry. فـ `main` بتلاقي كل الـ tests جاهزة.
- `__LINE__` = رقم السطر، عشان كل test ياخد اسم مختلف.
- **ليه `TEST_CONCAT` على مستويين؟** لأن `##` بيلزق الكلام **قبل** ما `__LINE__` يتحول لرقم. المستوى الإضافي بيجبر الـ preprocessor يحوّل `__LINE__` الأول. من غيره كان هيبقى اسمه `test_fn___LINE__` في كل الـ tests.

```cpp
#define CHECK_EQ(actual, expected) testing::checkEqual((actual), (expected), #actual " == " #expected, __FILE__, __LINE__)
```
- `#actual` = **stringizing**: بيحوّل الكود نفسه لنص، فلو فشل يطبعلك `result.totalSeekDistance() == 640LL` + القيمة الفعلية والمتوقعة + الفايل والسطر.

```cpp
#define CHECK_THROWS(statement) do { bool threw_ = false; try { statement; } catch (const std::exception&) { threw_ = true; } ... } while (false)
```
- `do { ... } while (false)` = trick معروف عشان الـ macro يتصرف كأنه statement واحد ويقبل `;` بعده من غير مشاكل جوه `if/else`.

- `runAll()`: يشغّل كل test جوه `try`، ويطبع `[PASS]` أو `[FAIL]`، وفي الآخر `22/22 tests passed`، ويرجع 0 لو كله نجح (عشان CMake/CI يفهموا).

### 12.2 `TestMain.cpp`
```cpp
int main() { return testing::runAll(); }
```

### 12.3 `CoreTests.cpp` — 15 test
| Test | بيتأكد من إيه |
|---|---|
| FCFS textbook | 640 والترتيب `98 183 37 ...` |
| FCFS waiting times | أول طلب استنى 45، الأخير 640، المتوسط 392.25 |
| SSTF textbook | 236 والترتيب `65 67 37 14 98 122 124 183` |
| SCAN down | 236 (رقم الكتاب) |
| SCAN up | 331 |
| C-SCAN | 382 بالقفزة، 183 من غيرها، والترتيب صح |
| LOOK | 299 up، 208 down |
| C-LOOK | 322 بالقفزة، 153 من غيرها |
| **400 workload عشوائي** | كل policy بتخدم كل طلب **مرة واحدة بالظبط**، مفيش wait سالب، الـ head **مابينطّش** (كل حركة بتبدأ من حيث انتهت اللي قبلها)، ومابيطلعش برا الديسك. ده **property-based testing** |
| Head idles | طلب بيوصل عند 30 والـ head واقف عنده → يتخدم عند 30 بانتظار 0 ومسافة 0 |
| SSTF starvation | SSTF maxWait > 2 × SCAN، وعنده starved، و SCAN مفيش |
| Jain = 1.0 | لو الكل استنى نفس الوقت |
| Best policy | على مثال الكتاب down، الأحسن seek = LOOK بـ 208، و FCFS مش optimal |
| Validation | head = 200 (برا)، cylinder سالب، `"12 abc"`، `"sideways"`، عدد arrivals غلط ← كلهم يرموا exception |
| File loading | `textbook.txt` بيتقري صح، `makePolicy("c_look")` و `"cscan"` شغالين و `"random"` = nullptr |

- `DISKSIM_DATA_DIR`: CMake بيبعت المسار الكامل لفولدر الداتا، و `make` بيشغّل من فولدر المشروع فـ `"data"` كفاية.

### 12.4 `MlTests.cpp` — 7 tests
| Test | بيتأكد من إيه |
|---|---|
| Features of textbook | الـ features محسوبة صح (8، spread، ahead 6/8، ...) |
| k-NN two groups | مجموعتين واضحتين (حوالين 0 وحوالين 5) → يصنّف صح بـ confidence > 99% |
| Refuses before training | `predict` قبل `fit` → exception |
| Same seed | نفس الـ seed → نفس الـ workloads (reproducibility) |
| Every pattern valid | كل الـ 5 patterns بتطلّع workloads سليمة |
| Labels are measured best | كل label فعلاً optimal |
| Recommender useful | optimal rate > 50%، وأهم حاجة: **أرقام المحاكاة بعد الـ ML هي هي بالظبط زي من غيره** (الـ ML مابيغيرش حاجة) |

---

## 13. ملفات الداتا data

| الفايل | فيه إيه | بيورّي إيه |
|---|---|---|
| `textbook.txt` | مثال Silberschatz | الأرقام المعروفة (640, 236, ...) |
| `starvation_sstf.txt` | طلب بعيد عند 190 + 120 طلب قريب (95..105) بيوصلوا كل 4 وحدات زمن، الـ head عند 100 | **SSTF بيجوّع الطلب البعيد**: استنى 574، والباقي كلهم 90 |
| `clustered.txt` | مجموعتين بعاد (حوالين 400 وحوالين 4600)، ديسك 5000 | FCFS بينط رايح جاي بين المجموعتين |
| `sequential.txt` | طلبات جاية مترتبة تصاعدياً | FCFS بيبقى زي أي خوارزمية ذكية |
| `edge_heavy.txt` | طلبات عند الطرفين والـ head في النص | تكلفة مشوار SCAN للحافة وقفزة C-SCAN |
| `random_arrivals.txt` | 15 طلب بيوصلوا على مدار الوقت | المحاكاة مع arrival times |

**ليه بالظبط 574 في الـ starvation؟** الـ head بيفضل يخدم الطلبات اللي بين 95 و 105 لأنها دايماً أقرب من 190. لحد ما الطلبات الجديدة تخلص (آخر واحد عند 476)، وبعدين بس يروح لـ 190. في SCAN و LOOK، الـ head رايح up من الأول فبيعدي على 190 في أول sweep ويخدمه عند 90.

---

## 14. ملفات البناء

### 14.1 `build.bat` (Windows + MSVC)
```bat
where cl >nul 2>nul
```
- هل الـ compiler `cl` موجود في الـ PATH؟ (`>nul 2>nul` = اخفي الـ output والأخطاء).
- لو مش موجود: يلاقي Visual Studio بـ `vswhere.exe` ويشغّل `vcvars64.bat` اللي بيظبط الـ environment.
- `for /r src %%f in (*.cpp)`: يلف على كل `.cpp` في `src` ماعدا `main.cpp` (عشان الـ tests ليها `main` بتاعتها).
- `setlocal enabledelayedexpansion` + `!VAR!`: في batch، المتغيرات جوه `for` و `if` لازم تتقري بـ `!` مش `%` عشان تاخد القيمة الجديدة.
- الـ flags:
  - `/std:c++17` النسخة.
  - `/EHsc` تفعيل exceptions.
  - `/W4` أعلى مستوى warnings معقول (والمشروع **0 warnings**).
  - `/O2` optimization.
  - `/utf-8`.
  - `/Iinclude` مكان الـ headers.
  - `/Fobuild\` الـ object files تروح `build\`.
- بيبني `bin\disksim.exe` و `bin\disksim_tests.exe`، ولو كتبت `build.bat test` يشغّل الـ tests.

### 14.2 `Makefile` (Linux / macOS)
```make
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
LIB_SRC  := $(shell find src -name '*.cpp' ! -name main.cpp)
LIB_OBJ  := $(LIB_SRC:%.cpp=build/%.o)
```
- `?=` = استخدم دي لو مش متحددة من برا (تقدر تكتب `make CXX=clang++`).
- `LIB_OBJ` = نفس أسماء الـ `.cpp` بس `.o` جوه `build/`.
```make
build/%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
```
- **pattern rule**: إزاي تعمل أي `.o` من الـ `.cpp` بتاعه. `$<` = أول dependency (الـ `.cpp`)، `$@` = الـ target (الـ `.o`).
- `-MMD -MP`: الـ compiler بيطلّع فايلات `.d` فيها الـ headers اللي كل `.cpp` بيعتمد عليها، و `-include` في آخر الـ Makefile بيقراهم. النتيجة: **لو عدّلت header، make بيعيد compile بس الفايلات اللي بتستخدمه**.
- `.PHONY` = أهداف مش فايلات (`test`, `demo`, `run`, `clean`).
- `@mkdir -p $(@D)` = اعمل فولدر الـ target لو مش موجود (`@` = ماتطبعش الأمر).

### 14.3 `CMakeLists.txt` (أي نظام)
- `file(GLOB_RECURSE ... src/*.cpp)` ثم `list(REMOVE_ITEM ... main.cpp)`.
- `add_library(disksim_core STATIC ...)`: **كل الكود (ماعدا main) library واحدة**، والبرنامج والـ tests الاتنين بيعملوا link عليها. فالكود بيتعمله compile مرة واحدة.
- `target_include_directories(... PUBLIC include)`: أي حد يعمل link على الـ library ياخد مسار الـ headers أوتوماتيك.
- `target_compile_definitions(disksim_tests PRIVATE DISKSIM_DATA_DIR=...)`: يبعت مسار الداتا للـ tests.
- `enable_testing()` + `add_test(...)`: عشان `ctest` يشغّل الـ tests.

### 14.4 `.gitignore`
- بيقول لـ git **مايرفعش**: `bin/`, `build/`, `results/` (حاجات بتتولد)، و `*.obj *.o *.d *.exe *.pdb *.ilk` (ملفات compile).

---

## 15. فولدر docs

| الفايل | إيه هو |
|---|---|
| `Disk_Scheduling_Report.docx` / `.pdf` | التقرير المكتوب (11 صفحة) |
| `Disk_Scheduling_Presentation.pptx` | السلايدز (14 سلايد) — النسخة `_updated` هي المصلحة |
| `demo_output.txt` | الـ output الكامل لـ `disksim --demo` (عشان تستشهد بالأرقام) |
| `figures/*.png` | 7 رسومات للتقرير والسلايدز |
| `tools/make_figures.py` | Python + matplotlib: بيقرا الـ CSVs من `results/` ويرسم الـ 7 صور |
| `tools/build_report.js` | Node.js + مكتبة `docx`: بيبني ملف الـ Word |
| `tools/build_slides.js` | Node.js + مكتبة `pptxgenjs`: بيبني الـ PowerPoint |
| `tools/README.md` | إزاي تعيد توليدهم |

**الـ 7 figures**:
1. `head_movement_textbook.png`: حركة الـ head للست على مثال الكتاب (6 رسومات صغيرة).
2. `textbook_metrics.png`: seek و wait للست.
3. `relative_seek_heatmap.png`: كل policy على كل workload، نسبة لأحسن واحدة.
4. `starvation.png`: انتظار الطلب #1 في كل policy.
5. `ml_vs_baselines.png`: الـ k-NN مقابل "دايماً X".
6. `ml_cross_validation.png`: اختيار k.
7. `ml_confusion.png`: الـ confusion matrix.

**مهم**: الأرقام اللي في التقرير والسلايدز **كلها طالعة من البرنامج نفسه** (من `results/*.csv`)، مش مكتوبة بالإيد.

---

## 16. قاموس C++

كل حاجة في اللغة استخدمناها في المشروع:

| الحاجة | مثال من المشروع | معناها |
|---|---|---|
| `#pragma once` | أول كل header | الـ header يتعمله include مرة واحدة بس حتى لو اتطلب كذا مرة |
| `namespace` | `namespace disksim::ml {` | تقسيم الأسماء عشان مايحصلش تعارض. `a::b` = nested (C++17) |
| anonymous namespace | `namespace { ... }` في الـ `.cpp` | الحاجات جواه مش ظاهرة برا الفايل (زي `static` للـ functions) |
| `using X = Y` | `using Time = long long;` | اسم مستعار للنوع |
| `enum class` | `Direction`, `Objective` | enum آمن مايتحولش لـ int لوحده |
| `struct` vs `class` | `Request` struct، `Simulator` class | نفس الحاجة؛ الفرق إن struct كله public افتراضياً. بنستخدم struct للداتا البسيطة و class للحاجات اللي ليها سلوك وحالة مخفية |
| default member initializer | `int cylinders = 200;` | قيمة افتراضية للعضو |
| `const` method | `int k() const` | مابتغيرش الـ object |
| `const T&` | `const Workload& workload` | تمرير بالـ reference من غير نسخ ومن غير تعديل |
| `virtual` / `= 0` | `virtual Decision decide(...) const = 0;` | function بتتحدد في الـ class الوارثة. `= 0` = لازم تتحدد (abstract) |
| `override` / `final` | `class SstfPolicy final` | override = أنا بعمل override. final = مفيش وراثة بعد كده |
| virtual destructor | `virtual ~SchedulingPolicy() = default;` | لازم لو بتمسح من pointer للـ base |
| `std::unique_ptr` / `make_unique` | `PolicyPtr` | pointer ذكي بيمسح لوحده، ملكية واحدة |
| `std::move` | `return std::move(policy);` | انقل بدل ما تنسخ |
| `std::optional<T>` | `nearestAhead` بترجع `optional<int>` | يا فيه قيمة يا مفيش (أحسن من −1 كقيمة سحرية) |
| `std::nullopt` | | optional فاضي |
| `if (init; cond)` / `if (const auto x = ...)` | في كل الـ policies | تعريف متغير جوه الـ if |
| lambda | `[](const Request& a, const Request& b) { return a.arrival < b.arrival; }` | function صغيرة بدون اسم. `[this]`/`[&]` = بتشوف إيه من برا |
| structured binding | `const auto [minIt, maxIt] = std::minmax_element(...)` | فك pair/tuple لمتغيرات (C++17) |
| `static` local | `static const std::vector<std::string> names = ...` | بتتعمل مرة واحدة وتفضل موجودة |
| `static` factory | `Decision::seekTo(...)` | function تابعة للـ class مش للـ object |
| `explicit` | `explicit Simulator(...)` | يمنع التحويل الضمني |
| `constexpr` | `constexpr double kTolerance = 1e-9;` | ثابت معروف وقت الـ compile |
| `static_cast<T>` | `static_cast<double>(x)` | تحويل نوع صريح وآمن |
| exceptions | `throw std::invalid_argument(...)`, `try/catch` | التعامل مع الأخطاء. `invalid_argument` = مدخل غلط، `runtime_error` = مشكلة وقت التشغيل، `logic_error` = bug في الكود |
| `std::vector` | في كل حتة | array بتكبر |
| `std::array<T, N>` | `FeatureVector` | array ثابتة الحجم |
| `std::stable_sort` | ترتيب الطلبات بالوصول | ترتيب بيحافظ على ترتيب المتساويين |
| `std::partial_sort` | k-NN | ترتيب أول k بس |
| `std::remove_if` + `erase` | `serveAllAtHead` | erase-remove idiom |
| `std::find_if`, `std::min_element`, `std::minmax_element`, `std::iota`, `std::clamp`, `std::transform` | | algorithms جاهزة في `<algorithm>`/`<numeric>` |
| `std::filesystem` | `create_directories`, `directory_iterator` | التعامل مع الفولدرات (C++17) |
| `std::ostream&` كـ parameter | `printWorkload(std::ostream& out, ...)` | الطباعة لأي مكان (شاشة، فايل، string) |
| `std::mt19937` | الـ generator | Mersenne Twister، مولّد أرقام عشوائية |
| `std::chrono` | قياس وقت التدريب | الوقت |
| macros | `TEST`, `CHECK_EQ` | استبدال نصي قبل الـ compile. `#x` = نص، `a##b` = لزق |
| digit separator | `2'000'000'000` | الـ `'` للقراءة بس (C++14) |
| raw string | `R"(...)"` في `usage()` | نص متعدد الأسطر من غير escape |

### مبادئ Clean Code اللي اتطبقت (قولهم في المناقشة)
- **Single Responsibility**: كل فايل/class ليه وظيفة واحدة.
- **Separation of Concerns**: المنطق (core/ml) منفصل عن العرض (io) والتفاعل (app).
- **Open/Closed**: عايز خوارزمية سابعة؟ اعمل class جديدة ترث `SchedulingPolicy` وضيفها في `makeAllPolicies()`. **مش محتاج تلمس الـ Simulator ولا المقاييس ولا الرسم.**
- **Strategy pattern**: الـ policies.
- **Factory**: `makePolicy` / `makeAllPolicies`.
- **DRY**: `Screens` مشتركة بين المنيو والـ demo.
- **أسماء واضحة** بدل الـ comments الكتير، وثوابت بأسماء (`kTolerance`) بدل أرقام سحرية.
- **Fail fast**: `validate()` بيرمي أخطاء واضحة من الأول.
- **Testable**: الـ core مالوش علاقة بالكونسول، فبيتختبر بسهولة.


---

## 17. النتائج ومعناها

### مثال الكتاب (up)
- **SSTF الأحسن** في المسافة (236) والانتظار (109.5).
- FCFS الأسوأ (640) وفيه 4 طلبات starved.
- C-SCAN و C-LOOK عندهم reversals = 0 (مابيعكسوش أبداً).

### Starvation (`starvation_sstf.txt`)
| Policy | Total seek | Avg wait | **Max wait** | Jain | Starved |
|---|---|---|---|---|---|
| FCFS | 898 | 304.21 | 422 | 0.947 | 12 |
| SSTF | 574 | **12.08** | **574** | **0.052** | 1 |
| SCAN | 601 | 105.40 | 203 | 0.763 | 0 |
| C-SCAN | 801 | 221.92 | 397 | 0.768 | 0 |
| **LOOK** | **478** | 37.61 | 185 | 0.352 | 0 |
| C-LOOK | 482 | 43.07 | 185 | 0.394 | 0 |

**إزاي تقرا الجدول ده في المناقشة**:
- SSTF عنده **أقل متوسط انتظار** (12) بس **أعلى max wait** (574) وأقل Jain (0.052). يعني: الأغلبية مبسوطة جداً، وطلب واحد مظلوم جداً. **ده تعريف الـ starvation بالأرقام.**
- الطلب #1 (عند 190): في كل الـ policies اتخدم عند الوقت 90، ماعدا SSTF عند **574**.
- FCFS عنده أعلى Jain (0.947) لأنه "عادل" في الظلم: الكل بيستنى كتير بالتساوي تقريباً.
- LOOK كسب الـ balanced لأنه أحسن توازن بين المسافة والانتظار ومفيش starvation.

### الـ ML
| Objective | k | k-NN optimal | أحسن baseline |
|---|---|---|---|
| balanced (الافتراضي) | 7 | **76.1%** (exact 70.9%، regret 3.34%) | always LOOK 68.7% |
| seek | 9 | 75.9% | always LOOK 70.1% |
| wait | 7 | 75.6% | always SSTF 66.4% |
| balanced + `--no-jump` | 21 | 96.1% | always C-LOOK **96.7%** |

**الملاحظة الأمينة (قولها لو اتسألت)**: لما القفزة **مش** محسوبة، C-LOOK بيكسب تقريباً دايماً (96.7%)، فالموديل مش بيضيف قيمة، والأحسن تستخدم C-LOOK على طول. الـ ML مفيد بس لما مفيش policy واحدة مسيطرة. **ده الكلام ده مكتوب في التقرير كـ limitation.**

**الـ demo**: الموديل اختار optimal في **13 من 16** workload (6 من data + 10 جديدة خالص). أكبر غلطة كانت في `unseen-1-clustered` بفرق 52.9%.

---

## 18. أسئلة المناقشة المتوقعة

**س: إيه الفرق بين SCAN و LOOK؟**
ج: SCAN بيروح لحد حافة الديسك قبل ما يعكس حتى لو مفيش طلبات هناك. LOOK بيعكس عند آخر طلب. في الكود الفرق سطر واحد: SCAN بيعمل `seekTo(edge, opposite)` و LOOK بيعمل `seekTo(head.position, opposite)`.

**س: إيه الفرق بين C-SCAN و SCAN؟**
ج: C-SCAN بيخدم في اتجاه واحد بس، وبعد الحافة بيقفز للناحية التانية من غير ما يخدم. ده بيخلي الانتظار متساوي أكتر لأن الطلبات اللي عند الطرفين مابتتظلمش.

**س: ليه SSTF بيعمل starvation؟ وريني.**
ج: لأنه دايماً بيختار الأقرب، فلو فيه طلبات قريبة بتيجي باستمرار، البعيد عمره ما بيبقى الأقرب. في `starvation_sstf.txt` الطلب عند 190 استنى 574 في SSTF و 90 في كل الباقي. وفيه unit test بيتأكد من ده.

**س: القفزة في C-SCAN بتتحسب ولا لأ؟**
ج: فيه رأيين في الكتب. إحنا بنحسبها افتراضياً (زي Silberschatz: 382)، وعاملينها toggle (`--no-jump` أو Settings) فتبقى 183. الـ demo بيعرض الاتنين في PART 4.

**س: الـ waiting time بتحسبه إزاي؟**
ج: وقت الخدمة − وقت الوصول، والوقت = المسافة اللي الـ head مشيها (1 cylinder = 1 وحدة). مبنحسبش rotational latency ولا transfer.

**س: إيه هو Jain's fairness index؟**
ج: `(Σx)² / (n·Σx²)`. لو كل الانتظارات متساوية = 1. لو واحد بس اللي استنى والباقي صفر = 1/n. كل ما يقل يبقى أظلم.

**س: إمتى بتعتبر الطلب starved؟**
ج: لو استنى أكتر من threshold، افتراضياً 2 × عدد الـ cylinders، لأن ده أكتر من لفة SCAN كاملة رايح جاي. وممكن يتغير بـ `--threshold`.

**س: إزاي الـ arrival times بتأثر على المحاكاة؟**
ج: الطلب مابيدخلش الـ ready queue غير لما وقته ييجي. لو مفيش حاجة جاهزة الـ head بيستنى. وفي الـ sweep policies لو طلب جه والـ head ماشي، الـ head بيقف عند اللحظة دي والـ policy بتعيد التفكير عشان ممكن تخدمه في السكة.

**س: ليه الـ policy مش هي اللي بتحرك الـ head؟**
ج: Strategy pattern. الـ policy بتقول "روح فين" بس، والـ Simulator هو اللي بيحرك ويحسب الوقت ويسجل. فكل الخوارزميات بتشترك في نفس الـ engine والمقاييس والرسم، وكل خوارزمية بقت 5-15 سطر، وإضافة واحدة جديدة مش محتاجة تغيير في أي حاجة تانية.

**س: ليه اخترت k-NN؟**
ج: الـ brief طالبه، وبسيط ومكتوب from scratch، وبيقدر يوريك الأمثلة اللي بنى عليها قراره (explainable).

**س: الـ labels جت منين؟**
ج: من المحاكاة نفسها. ولّدنا 3000 workload، وشغّلنا الست policies على كل واحد، والـ policy اللي كسبت هي الـ label. يعني الموديل بيتعلم من الحقيقة المقاسة.

**س: إزاي اخترت k؟**
ج: 5-fold cross-validation على الـ training set بس، من {1,3,5,7,9,11,15,21}. الـ test set ماتلمسش. اتختار k = 7.

**س: ليه عملت standardization؟**
ج: عشان الـ features بوحدات مختلفة. queue length من 5 لـ 40، و spread من 0 لـ 1. من غير الـ scaling، الـ queue length هيسيطر على المسافة.

**س: إيه الفرق بين accuracy و optimal rate؟**
ج: accuracy = قال نفس الـ policy بالظبط. optimal = قال policy بنفس الكفاءة. ساعات SCAN و LOOK بيطلعوا نفس الرقم بالظبط، فلو الموديل قال SCAN والـ label LOOK، ده مش غلط فعلياً.

**س: إزاي تثبت إن الموديل مفيد؟**
ج: قارناه بـ baselines: "دايماً استخدم LOOK" بيكون optimal في 68.7%، والموديل 76.1%. وكمان جربناه على 10 workloads جديدة خالص من seed مختلف.

**س: هل الـ ML بيغير نتيجة المحاكاة؟**
ج: لأ. هو hint بس. `verify()` بتشغّل المحاكاة الكلاسيكية وهي اللي بتحكم، وفيه test بيتأكد إن الأرقام هي هي.

**س: ليه كتبت الـ random distributions بإيدك؟**
ج: عشان `std::uniform_int_distribution` وأخواتها ممكن يطلّعوا أرقام مختلفة على MSVC و g++، لكن `mt19937` نفسه متحدد في الـ standard. فكتبناها فوقه عشان الداتا تبقى هي هي على أي compiler.

**س: إيه limitations المشروع؟**
ج:
- مبنحسبش rotational latency و transfer time.
- الداتا synthetic (مولّدة) مش traces من هارد حقيقي.
- لما القفزة مش محسوبة C-LOOK بيكسب تقريباً دايماً فالـ ML مالوش لازمة.
- الـ build على Linux/g++ ما اتجربش فعلياً (اتجرب MSVC بس).

**س: إزاي ضمنت إن الكود صح؟**
ج: 22 unit test. منهم:
- أرقام الكتاب بالظبط.
- 400 workload عشوائي (property tests: كل طلب يتخدم مرة واحدة، الـ head مابينطّش، مفيش wait سالب).
- الـ starvation.
- الـ validation.
- الـ ML.
- وكمان 0 compiler warnings على `/W4`.

**س: لو عايز تضيف خوارزمية جديدة (مثلاً N-Step SCAN)؟**
ج:
1. class جديدة في `Policies.hpp` ترث `SchedulingPolicy`.
2. فايل `.cpp` فيه `decide`.
3. سطر في `makeAllPolicies()`.

المقاييس والرسم والمقارنة والـ ML كلهم هيشتغلوا عليها أوتوماتيك.

**س: إيه علاقة ده بالـ OS؟**
ج: الـ OS (الـ I/O scheduler في الـ kernel) هو اللي بيرتب طلبات الهارد. Linux مثلاً كان عنده elevator schedulers (زي deadline و CFQ) مبنية على أفكار SCAN/LOOK مع حماية من الـ starvation. ونفس أفكار CPU scheduling اللي في المحاضرات (FCFS، shortest first، starvation، fairness) بتتطبق هنا بس على حركة الـ head.

---

## 19. إزاي تشغل كل حاجة

**Windows (اللي عندك)**:
```powershell
cd "C:\DATA\universty\4th Level\First Term\OS\Final Project\DiskSchedulingSimulator"
.\build.bat test                                   # يبني ويشغّل الـ 22 test
.\bin\disksim.exe                                  # المنيو التفاعلي
.\bin\disksim.exe --demo                           # العرض الكامل (للمناقشة)
.\bin\disksim.exe --demo --export                  # + CSV و SVG في results/
.\bin\disksim.exe --file data\textbook.txt         # مقارنة على فايل
.\bin\disksim.exe --file data\textbook.txt --policy sstf
.\bin\disksim.exe --evaluate                       # تقييم الـ ML بس
.\bin\disksim.exe --file data\textbook.txt --no-jump
.\bin\disksim.exe --evaluate --objective seek
.\bin\disksim.exe --help
```

**Linux**:
```bash
make test
make demo
./bin/disksim
```

**نصايح للمناقشة**:
1. ابدأ بـ `--demo` وامشي على الـ 5 Parts، كل part بيقابل متطلب من الـ brief.
2. افتح `results/textbook/sstf.svg` في الـ browser عشان رسمة الـ head تبان حلوة.
3. لو اتسألت عن خوارزمية، افتح فايلها في `src/core/policies/`؛ كلها 10-20 سطر.
4. لو اتسألت عن الـ ML، شغّل المنيو → 6 → هيوريك الـ features وأقرب الجيران والتحقق.
5. خلي `docs/demo_output.txt` مفتوح عشان الأرقام.
