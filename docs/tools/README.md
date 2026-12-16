# Regenerating the report and slides

All numbers in the report and slides come from the program's own exported results.
Run these from the project folder:

```bash
./bin/disksim --demo --export > docs/demo_output.txt   # writes results/*.csv and SVG charts
python docs/tools/make_figures.py                     # needs matplotlib -> docs/figures/*.png
npm install docx pptxgenjs                            # once
node docs/tools/build_report.js                       # -> docs/Disk_Scheduling_Report.docx
node docs/tools/build_slides.js                       # -> docs/Disk_Scheduling_Presentation.pptx
```

After building the report, open it in Word and update the table of contents
(right-click it, then choose Update Field). Then save it as PDF if you need a PDF copy.
