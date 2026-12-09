
# Thesis LaTeX Workflow

## Section Depth Guidelines

When deciding whether to use sub-sub-sections (e.g., 2.2.1, 2.2.2) vs structured paragraphs within a section:
- **≥2 pages of content** → use sub-sections (e.g., 2.2.1, 2.2.2)
- **<2 pages of content** → use structured paragraphs with `\paragraph{}` bold headings
- Never go deeper than 3 numbering levels (e.g., 2.2.1 is fine, 2.2.1.1 is not)

## Writing Workflow (Section Authoring)

When asked to write a specific section (e.g., "write 1.1", "write §2.3", "γράψε 6.2.1"):

1. **Parse the section reference** — map "1.1" to "§1.1" in `docs/thesis-helper/sections.md`
2. **Read `docs/thesis-helper/sections.md`** — find the exact section entry, which contains:
   - Content description (what to write about)
   - `<!-- FIGURE: ... -->` annotations (figures to create/reference)
   - `<!-- PSEUDOCODE: ... -->` annotations (algorithm boxes to include)
   - `<!-- NOTE (συγγραφή): ... -->` annotations (writing guidance)
3. **Read `docs/thesis-helper/reference_map.md`** — find the corresponding section to identify:
   - Source files to read for content (paths relative to repo root)
   - Category tags (Research Notes, Source Code, Writing Draft, etc.)
   - Key phrases / anchors to search within those files
   This is a **starting point, not a restriction**. The reference map captures known local sources, but you should also:
   - Search the web for relevant academic papers, standards documents, and technical references
   - Add online sources and citations to `bibliography/references.bib` when they strengthen the content
   - Use your own knowledge to fill gaps not covered by the listed files
4. **Read the referenced source files** — extract the technical content from the files listed in the reference map
5. **Supplement with external research** — search the web for additional context, related work, or authoritative sources that enrich the section (especially for theoretical background, related work, and comparison sections)
6. **Write the LaTeX** — in the appropriate chapter file (`docs/thesis/chapters/XX-name.tex`)
7. **Create all annotated figures** — for each `<!-- FIGURE: ... -->` annotation in the section entry:
   - If the figure is programmatic (timeline, flowchart, diagram, bar chart, pie chart): create a TikZ/pgfplots source file in the appropriate `figures/chN-name/` subdirectory and `\input{}` it inside a `figure` environment (e.g., `\input{figures/ch2-background/my-figure}`)
   - If the figure requires external data (photo, logo, screenshot): insert `\missingfig{description}` with a `% SOURCE: <url or search terms>` comment so the author can acquire it
   - Every figure MUST be referenced in the prose BEFORE it appears (or on the same page)
8. **Verify** — only if you added/changed LaTeX structure (new commands, environments, cross-references, bibliography entries, or figures): run `cd docs/thesis && make pdf` and confirm 0 errors, 0 undefined references. **Skip this step for pure prose edits** (adding/editing paragraph text with no new `\ref`, `\cite`, `\label`, or command calls).

### Writing Rules

- Write in **Greek** (monotonic) as the primary language
- Use `\begin{english}...\end{english}` for multi-sentence English passages
- Inline English technical terms (algorithm names, ISA names) don't need language switching
- Use the custom macros defined in `docs/thesis/preamble/macros.tex`: `\HQC`, `\Zbc`, `\insn{clmul}`, `\instret`, `\GF{2}`, `\BigO{n^2}`, etc. Check this file before defining new commands — the macro likely already exists.
- Use `\gls{key}` for acronyms on first use (defined in `preamble/glossary.tex`). Use `\defterm{term}` for conceptual/technical terms on first definition that are NOT acronyms (e.g., `\defterm{carry-less multiplication}`, `\defterm{strip-mining}`).
- Use `\cref{label}` / `\Cref{label}` for cross-references (cleveref — preferred over `\autoref`)
  - `\cref{fig:x}` → "σχήμα 3.1" (mid-sentence) | `\Cref{fig:x}` → "Σχήμα 3.1" (sentence start)
  - Multiple refs: `\cref{fig:a,fig:b}` → "σχήματα 3.1 και 3.2" (auto-plural)
- Use `\cite{key}` for citations — add entries to `bibliography/references.bib` if missing
- **URL verification for bibliography**: Before adding any `\url{}` to a `@misc` bib entry, use `web_fetch` to confirm the URL returns a valid page (not 404/403). Government URLs are especially unstable (administration changes, domain migrations). Prefer stable archives: `quantum.gov`, `nist.gov`, DOI links, or `web.archive.org` snapshots over transient pages like `whitehouse.gov` or `media.defense.gov`.
- For figures: create TikZ source or describe with `\includegraphics` placeholder
- If a figure cannot be produced programmatically (TikZ/pgfplots), insert `\missingfig{description}` and add a comment `% SOURCE: <url or search terms>` so the author can acquire it manually. For logos and external diagrams, check `figures/` first — if not present, note the acquisition path in the comment.
- For pseudocode: use `algorithm2e` environment with Greek keywords (Είσοδος, Έξοδος, etc.)
- For code listings: use inline `lstlisting` (there is no `code/` directory; create `docs/thesis/code/` if `\lstinputlisting` is ever needed)
- **Math punctuation**: equations that end a sentence take a period inside the `equation` environment

### Rhetorical & Argumentative Structure

- **Claim → Evidence → Implication**: Every paragraph that presents a result follows this pattern. State the claim, present the data/citation, then explain what it means for the reader.
- **Motivation before mechanism**: Before explaining *how* something works, explain *why* the reader should care. One sentence of context before diving into detail.
- **Signposting**: Use explicit logical connectors between paragraphs and sections. The reader should never wonder "why am I reading this now?" Examples:
  - "Δεδομένου ότι..." (Given that...)
  - "Ωστόσο, η προσέγγιση αυτή παρουσιάζει..." (However, this approach presents...)
  - "Κατά συνέπεια..." (Consequently...)
  - "Προκειμένου να..." (In order to...)
  - "Σε αντίθεση με..." (In contrast to...)
- **Paragraph opening sentences** must be topic sentences — they state the paragraph's point. Never open with a citation or a subordinate clause.
- **Section transitions**: The last sentence of a section should bridge to the next. Avoid abrupt endings.

### Sentence-Level Quality

- **One claim per sentence**: If a sentence has two independent claims, split it. Long compound sentences obscure causality.
- **Subject-verb proximity**: Keep the subject and main verb close together. Avoid long parenthetical insertions between them.
- **Concrete over abstract**: Prefer "μειώνει τον αριθμό εντολών κατά \pct{47}" over "επιτυγχάνει σημαντική βελτίωση". Quantify whenever possible.
- **Eliminate hedging unless warranted**: Don't write "φαίνεται ότι" or "ενδεχομένως" when you have data. State facts directly. Reserve hedging for genuinely uncertain claims.
- **Parallel structure**: Lists, comparisons, and enumerations must use grammatically parallel forms.
- **Verb tense consistency**:
  - Present tense for established facts and algorithm descriptions ("Ο Karatsuba διαιρεί...")
  - Past tense (passive) for experimental actions ("Μετρήθηκε...", "Εκτελέστηκε...")
  - Present tense for results that still hold ("Τα αποτελέσματα δείχνουν...")

### Scientific Register & Tone

- **Formal but not pompous**: Avoid colloquialisms, but also avoid unnecessarily ornate phrasing. "Παρατηρείται ότι" is fine; "Δύναται να παρατηρηθεί ότι" is bloated.
- **Passive voice throughout**: Use passive constructions consistently ("παρουσιάζεται", "μετρήθηκε", "επιτυγχάνεται"). Never first-person singular or plural. Examples:
  - ✅ "Στην παρούσα εργασία προτείνεται..." (not "προτείνουμε")
  - ✅ "Η υλοποίηση αξιολογήθηκε..." (not "αξιολογήσαμε")
  - ✅ "Τα αποτελέσματα επιβεβαιώνουν..." (impersonal subject, active verb — acceptable)
- **Precision of attribution**: Distinguish between what *this work* did vs. what *others* did vs. what *is generally known*. Use citations for the latter two.
- **Avoid value judgments without evidence**: Don't call something "κομψό" or "ανώτερο" — show the data that demonstrates superiority.
- **Technical term consistency**: Once a term is introduced (e.g., "πολυωνυμικός πολλαπλασιασμός"), use it consistently. Don't alternate with synonyms for variety — clarity trumps style.

### Comparison & Related Work Patterns

When comparing approaches (e.g., this implementation vs. prior work):
- **Same metrics, same conditions**: Always state the comparison basis explicitly ("σε ίδιο security level", "στον ίδιο simulator")
- **Table first, prose second**: Present the comparison table, then discuss the most important rows in prose. Don't repeat every number.
- **Acknowledge limitations**: If a comparison is not apples-to-apples, state why explicitly. This builds credibility.
- **Use relative AND absolute numbers**: "Η υλοποίηση απαιτεί \cycles{1234567} εντολές, \pct{47} λιγότερες από την αναφορά (\cycles{2345678})."

### Figure/Table Integration in Prose

- **Never drop a figure without discussion**: Every figure/table must be referenced in the text *before* it appears (or on the same page). The text must explain what the reader should observe.
- **Caption self-sufficiency**: A reader skimming only figures should understand the key point from the caption alone. Include the "so what" in the caption.
- **Refer to specific elements**: "Όπως φαίνεται στο \cref{fig:speedup}, η στήλη \texttt{zvbc} υπερτερεί κατά..." — not just "βλ. \cref{fig:speedup}".

### Chapter Opening and Closing Patterns

- **Chapter opening** (2–3 sentences): State what this chapter covers and why it matters in the thesis narrative. Connect to the previous chapter.
- **Chapter closing** (1 paragraph): Summarize the key takeaway and bridge to the next chapter. Pattern: "Στο παρόν κεφάλαιο παρουσιάστηκε X. Το βασικό εύρημα είναι Y. Στο επόμενο κεφάλαιο, Z."
- **Section opening**: First sentence states the section's purpose. Never start with background — that comes second.

### Section-to-Chapter File Mapping

| Sections | File |
|----------|------|
| §1.x | `chapters/01-introduction.tex` |
| §2.x | `chapters/02-theoretical-background.tex` |
| §3.x | `chapters/03-risc-v-architecture.tex` |
| §4.x | `chapters/04-related-work.tex` |
| §5.x | `chapters/05-experimental-setup.tex` |
| §6.x | `chapters/06-polymul-optimization.tex` |
| §7.x | `chapters/07-kernel-optimization.tex` |
| §8.x | `chapters/08-results.tex` |
| §9.x | `chapters/09-discussion.tex` |
| §10.x | `chapters/10-conclusions.tex` |

### Key Reference Files (relative to repo root)

- `docs/thesis-helper/sections.md` — authoritative outline with content descriptions
- `docs/thesis-helper/reference_map.md` — maps sections → source files for content (consult this first when writing any section)
- `docs/thesis-helper/writing/*.md` — pre-written analysis drafts (ready to convert to LaTeX)
- `docs/thesis-helper/optimizations/*.md` — detailed optimization narratives
- `docs/thesis-helper/notes/*.md` and `docs/thesis-helper/notes/*.txt` — raw research notes
- `results/simulation/benchmarks/{components,kem,vlen_scaling}/` and `results/hardware/{benchmarks,profiling}/` — CSV data for tables and charts (only `*_latest.csv` files are tracked)
- Web sources — search for academic papers, RFCs, and official documentation to supplement local files

## Project Structure

The thesis lives in `docs/thesis/` with this layout:
- `main.tex` — master document (do not add content here, only \include/\input)
- `preamble/packages.tex` — all \usepackage declarations
- `preamble/settings.tex` — geometry, hyperref, listings config
- `preamble/macros.tex` — custom commands (\HQC, \Zbc, \instret, etc.)
- `chapters/01-introduction.tex` through `chapters/10-conclusions.tex`
- `frontmatter/` — titlepage, abstracts
- `appendices/` — appendix chapters
- `bibliography/references.bib` — biblatex entries (IEEE style)
- `figures/` — TikZ source files and images, organized per-chapter:
  - `figures/ch1-introduction/` — Chapter 1 figures
  - `figures/ch2-background/` — Chapter 2 figures
  - `figures/ch3-riscv/` — Chapter 3 figures
  - `figures/ch4-related-work/` — Chapter 4 figures
  - `figures/ch5-setup/` — Chapter 5 figures
  - `figures/ch6-polymul/` — Chapter 6 figures
  - `figures/ch7-kernels/` — Chapter 7 figures
  - `figures/ch8-results/` — Chapter 8 figures
  - `figures/ch9-discussion/` — Chapter 9 figures
  - `figures/roofline/` — Roofline model figure
  - `figures/appendix-algebra/` — Appendix figures (GF(2) algebra)
  - `figures/common/` — Shared assets (logos, etc.)
  - `figures/thesis-tikz-styles.tex` — shared TikZ styles

## Build System

- Engine: **LuaLaTeX** (configured in `.latexmkrc`)
- Build output: `docs/thesis/build/main.pdf`
- Build command: `make pdf` (from `docs/thesis/`)
- Continuous: `make watch`
- Clean: `make clean`
- Word count: `make count`
- Lint (chktex): `make lint`
- List all outstanding TODOs: `make todos`
- Export for submission: `make export`
- Other targets: `open`, `rebuild`, `rebuild-full`, `extern-clean` (TikZ externalization cache), `chapter-only`

### Print vs Digital PDF

The `\ifdigital` toggle in [preamble/settings.tex](docs/thesis/preamble/settings.tex) controls link visibility:
- `\digitaltrue` (default) — colored navy links for screen reading
- To build a **print/submission PDF**: comment out `\digitaltrue` in `preamble/settings.tex` (one line)

## Language

- Primary: **Greek** (polyglossia, monotonic)
- Secondary: **English** (use `\begin{english}...\end{english}` for English blocks)
- Technical terms in English stay inline without language switching
- Body: Libertinus Serif (elegant, matched math)
- Headings: Libertinus Sans (same family, sans-serif contrast)
- Code: Fira Mono (clear char disambiguation)
- Math: Libertinus Math (matched companion)

## Cross-References

- Prefer **`\cref{label}`** / **`\Cref{label}`** (cleveref) over `\autoref{}` for all new text
  - `\cref` is lowercase (mid-sentence): "βλ. σχήμα 3.1"
  - `\Cref` is uppercase (start of sentence): "Σχήμα 3.1 δείχνει..."
  - Multiple refs collapse automatically: `\cref{fig:a,fig:b}` → "σχήματα 3.1 και 3.2"
- **NEVER use comma-separated multi-ref `\cref{ch:a,ch:b}` for chapter-level labels.** The Greek cleveref configuration does not define `\crefpairconjunction` for chapters, causing an "Undefined control sequence" error. Instead, write separate refs joined manually: `\cref{ch:a} και στο \cref{ch:b}`. Multi-ref works fine for figures, tables, sections, and equations — only chapter-level pairs are broken.
- Use `\ref{label}` only when you need the bare number without the type name
- **Forward references to unwritten sections**: When writing a section that cross-references a section in another chapter that hasn't been written yet, **always add the target label as a stub** in the destination chapter file immediately. Create the `\subsection{}` (or `\section{}`) heading with its `\label{}` in the correct position — even if the content is empty. This ensures:
  - The `\cref{}` resolves correctly today (no undefined reference warnings)
  - The label is already in place when the target section is eventually written
  - No manual fixup is needed later
  - Example: if §1.3 references `\cref{sec:extension-naming}` in chapter 3, add `\subsection{...}\label{sec:extension-naming}` to `03-risc-v-architecture.tex` now, even if the subsection body is empty
- Label conventions:
  - Chapters: `ch:name` (e.g., `ch:introduction`)
  - Sections: `sec:name` (e.g., `sec:quantum-threat`)
  - Subsections: `ssec:name` or `sec:name` (either is fine, be consistent within a chapter)
  - Figures: `fig:name`
  - Tables: `tab:name`
  - Equations: `eq:name`
  - Algorithms: `alg:name`
  - Listings: `lst:name`

## Custom Macros (defined in macros.tex)

- `\HQC`, `\KEM`, `\KeyGen`, `\Encaps`, `\Decaps` — algorithm names
- `\Zbc`, `\Zbb`, `\Zvbc`, `\Zvbb`, `\RVV` — ISA extensions (sans-serif bold)
- `\insn{name}` — instruction name (monospace)
- `\instret`, `\VLEN`, `\VLMAX`, `\SEW`, `\LMUL` — metrics (monospace)
- `\GF{2}`, `\GFpoly`, `\GFquot{N}` — math notation
- `\BigO{n^2}` — complexity
- `\code{text}` — inline code
- `\defterm{term}` — first use of a defined term (bold italic)
- `\q{text}` — canonical quotation via `\enquote{}` (respects language)

### Numbers and Units (siunitx)

- **Always** use `\num{12345}` for standalone numbers in prose: produces "12,345" with thin-space grouping
- Use `\SI{3.2}{\giga\hertz}` for quantities with units
- Use `\SI{32.5}{\percent}` or `\pct{32.5}` for percentages
- Use `\speedup{1.47}` for speedup ratios: produces "×1.47"
- Use `\cycles{1234567}` for cycle counts (alias for `\num{}`)
- Use `\SIrange{1}{4}{\mega\hertz}` for ranges: produces "1–4 MHz"

### Draft Helpers (disable before final submission)

- `\todo{text}` — orange margin note (from `todonotes`)
- `\itodo{text}` — inline blue TODO box (for long notes)
- `\missingfig{description}` — figure placeholder with grey box
- `\missingcite` — inline orange "CITATION NEEDED" marker
- `\placeholder{text}` — inline grey placeholder for missing prose
- Run `make todos` to list all outstanding markers across all files

### Acronyms: `\gls{}` First-Use Expansion

All acronyms are defined in `preamble/glossary.tex`. Use `\gls{}` in running prose:

| Command | Output (1st use) | Output (subsequent) |
|---------|-----------------|---------------------|
| `\gls{hqc}` | Hamming Quasi-Cyclic (\textsc{hqc}) | \textsc{hqc} |
| `\Gls{hqc}` | Hamming Quasi-Cyclic (\textsc{hqc}) | \textsc{hqc} |
| `\glspl{pqc}` | Post-Quantum Cryptography (\textsc{pqc}s) | \textsc{pqc}s |

- Use `\gls{key}` in body text; `\HQC` / `\Zbc` etc. are for headings/math/captions where expansion is unwanted
- Abstracts are reset automatically: first-use tracking restarts from `\mainmatter`
- To add a new acronym: add `\newabbreviation{key}{ABBR}{Full Name}` to `preamble/glossary.tex`
- The acronym list in `appendices/acronyms.tex` is auto-generated from the `\newabbreviation` entries via `\printnoidxglossary` (no `makeglossaries` step needed)

### Code Listings: Always Use `listings`, Never `minted`

For **RISC-V assembly** use `language=[RISC-V]Assembler` — our custom keyword list covers all vector-crypto instructions (`vclmul`, `vbrev8`, `vandn`, etc.) that Pygments has zero knowledge of. Minted would downgrade to generic text. Keep `listings` for all code.

### Colored Boxes

The emphasis boxes (`definitionbox`, `keyresultbox`, `remarkbox`) were removed from `macros.tex`. Do not use them; present definitions and key results in plain prose, equations, or tables.

## Writing Guidelines

- One chapter per file, one file per chapter
- Use `\todo{text}` (todonotes, visible in PDF) for sections not yet written; `% TODO:` for invisible notes
- Keep paragraphs focused — one idea per paragraph
- Use `\begin{english}...\end{english}` for multi-sentence English passages
- Inline English technical terms don't need language switching
- Bibliography: add entries to `bibliography/references.bib`, cite with `\cite{key}`
- **Bibliography numbering**: biblatex is configured with `sorting=none` (IEEE style, numbered by order of first citation in the document). The first `\cite{}` in the text gets [1], the second gets [2], etc. Plan citation order accordingly — the first reference cited should be the most contextually important.
- Pseudocode: use `algorithm2e` environment
- Code listings: use inline `lstlisting`
- Figures: prefer TikZ/pgfplots for programmatic figures, `\includegraphics` for external
- Figure subdirectory mapping (place new figures in the correct chapter folder):
  - Chapter 1 → `figures/ch1-introduction/`
  - Chapter 2 → `figures/ch2-background/`
  - Chapter 3 → `figures/ch3-riscv/`
  - Chapter 4 → `figures/ch4-related-work/`
  - Chapter 5 → `figures/ch5-setup/`
  - Chapter 6 → `figures/ch6-polymul/`
  - Chapter 7 → `figures/ch7-kernels/`
  - Chapter 8 → `figures/ch8-results/`
  - Chapter 9 → `figures/ch9-discussion/`
  - Chapter 10 → `figures/ch10-conclusions/` (create when needed)
  - Appendices → `figures/appendix-algebra/` (or a new `figures/appendix-<name>/`)
  - Roofline → `figures/roofline/`
  - Shared (logos, etc.) → `figures/common/`
- Use `\missingfig{caption}` as a placeholder until a figure is ready

### Paragraph & Flow Discipline

- **Minimum paragraph length**: 3 sentences. A single sentence is not a paragraph — merge it or expand it.
- **Maximum paragraph length**: ~10–12 sentences. If longer, find a natural split point.
- **Logical flow within a paragraph**: General → Specific → Consequence. Or: Context → Statement → Evidence.
- **No orphan definitions**: If a term is defined, it must be used within the next 2 paragraphs. Don't define things "for later."
- **Forward references sparingly**: "βλ. §X.Y" is acceptable for detail deferral, but the current section must still be self-contained enough to follow without jumping.

### Scientific Writing Rules

- **Numbers**: always use `\num{}` or `\SI{}` for quantities — never raw digits in prose for numbers ≥1000
- **Percentages**: `\pct{32.5}` not "32.5%"
- **Speedups**: `\speedup{1.47}` not "1.47x" or "1.47×"
- **Equations end in punctuation**: if an equation ends a sentence, put `.` inside the `equation` env
- **Quotes**: use `\q{term}` (→ `\enquote{}`) not raw `"term"` or ``term''
- **i.e./e.g.**: use `\ie` and `\eg` — they include the trailing comma: "\ie, the result is..."
- **Dashes**: polyglossia Greek **breaks** the `--`/`---` TeX ligature mechanism in LuaLaTeX. Use Unicode characters directly:
  - En-dash (ranges): type `–` (U+2013) directly, e.g. `2016–2024`, `σελ.~12–15`
  - Em-dash (parenthetical): type `—` (U+2014) directly, e.g. `ευάλωτα — δεν αρκεί`
  - **NEVER** use `--` or `---` in `.tex` files — they will render as literal hyphens in the PDF
  - In TikZ/pgfplots code, `--` is path syntax (not a dash) and must remain as-is
  - Tip: most editors can insert these via compose key (Compose + - + - = –) or character map
- **Heading subtitles**: use a colon (`:`) as the separator in `\chapter{}` / `\section{}` titles — never `---`. Example: `\section{Scalar Path: Karatsuba με \Zbc}` not `\section{Scalar Path --- Karatsuba με \Zbc}`
- **Passive vs active**: use passive voice consistently throughout; active voice only when the subject is an algorithm, system, or method (not a person)
- **Avoid**: "As can be seen", "It is worth noting", "Obviously" — cut these filler phrases

### Anti-Patterns (Blacklist)

Avoid these constructions — they weaken scientific prose:
- ❌ "Είναι γνωστό ότι..." → Just state the fact with a citation
- ❌ "Αξίζει να σημειωθεί ότι..." → If it's worth noting, just note it directly
- ❌ "Στην παρούσα ενότητα θα παρουσιαστεί..." → Start presenting directly
- ❌ "Τέλος, αξίζει να αναφερθεί..." → Cut "αξίζει", just state it
- ❌ "Όπως αναφέρθηκε παραπάνω..." → Use `\cref{}` to the specific section instead
- ❌ Rhetorical questions in scientific text → Convert to declarative statements
- ❌ "κ.λπ." at the end of incomplete lists → Either complete the list or use "μεταξύ άλλων" before it
- ❌ Starting consecutive paragraphs with the same word/structure
- ❌ Paragraphs shorter than 3 sentences (except in itemized contexts)
- ❌ Paragraphs longer than ~12 sentences — split them
- ❌ "Προφανώς..." / "Είναι προφανές ότι..." → Nothing is obvious; prove it or cite it
- ❌ "πολύ σημαντικό/ενδιαφέρον" without quantification → Replace with measurable claims

### Data in Tables and Figures

Benchmark data lives under `results/simulation/benchmarks/` and `results/hardware/<board>/benchmarks/` (`*_latest.csv`; `k3/` is the SpacemiT K3 X100, `x60/` is historical BPI-F3 data). Tables and figures **bake the numbers in as literals** (no `pgfplotstable` import). Every table/figure that uses measured data must carry a header comment pointing to its source CSV (and ideally the commit), e.g.:
```latex
% Source: results/simulation/benchmarks/kem/sim_kem_vector-zvk_latest.csv
```
When the data changes, update the literals and the `% Source:` comment together.

## Verification After Changes

**Only run the build when structural changes were made** — new commands, environments, cross-references (`\cref`, `\label`), citations (`\cite`), bibliography entries, figures, or listings. Pure prose edits (rewriting paragraph text, fixing wording) do not require a rebuild.

When a rebuild is needed:
```bash
cd docs/thesis && make pdf
```
Confirm: 0 errors, 0 undefined references in the log.

## Outline Reference

The complete thesis outline is in `docs/thesis-helper/sections.md`. Use it as the authoritative
structure guide when writing chapter content.

## Factual Accuracy: Mandatory Web Verification

When writing thesis content, distinguish between **conceptual knowledge** (how algorithms work, architectural principles) and **specific factual claims** (dates, version numbers, performance figures from third parties, organizational decisions). Conceptual knowledge can be stated from training data. Specific factual claims MUST be verified against primary sources via web search before inclusion.

### Claims that REQUIRE web verification before writing:

- **Dates**: ratification dates, publication dates, announcement dates, deadlines
- **Version numbers**: specification versions, software release versions
- **Numerical claims from external sources**: benchmark numbers from other papers, parameter sizes from standards, counts (e.g., "69 submissions")
- **Organizational decisions**: which body ratified what, which profile mandates which extension
- **Quotes and attributions**: who said what, in which document

### Verification procedure:

1. Before writing any date, version, or external numerical claim into `.tex`, perform a `web_search` targeting the primary source (official spec repo, RISC-V International announcements, NIST publications)
2. Cross-reference at least one authoritative source (GitHub repo tags, official press releases, published standards documents)
3. If the web search is inconclusive, use `\missingcite` or `\todo{verify: ...}` as a placeholder rather than guessing
4. For RISC-V extension dates specifically: the ratification date is when the RISC-V board vote passed (often weeks before the public press release) — prefer the formal ratification month over the announcement date

### Known pitfalls (from past errors):

- RISC-V Scalar Crypto (Volume I: Zkn, Zks, Zbkb) ≠ Vector Crypto (Volume II: Zvbc, Zvbb, Zvkg). They were ratified in different years (2022 vs 2023).
- The "V" Vector Extension formal ratification was November 2021; the December 2021 date is the press release.
- NIST round dates: the "call for proposals" was December 2016, Round 1 submissions closed November 2017 — don't conflate.
