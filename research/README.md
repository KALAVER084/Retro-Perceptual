# The Picture Chain from Game Console to CRT Phosphor: NTSC and PAL

Two self-contained data records of the analog video chain, from game console to CRT phosphor: console clocks and encoders, cables, TV decoders, the beam, masks, phosphors and glass. Every value comes with its source, how sure it is, and how to check it. The two follow the same plan section by section; each stands on its own.

- `CRT-picture-chain-record.md` / `.pdf`: NTSC (North America, Japan).
- `PAL-picture-chain-record.md` / `.pdf`: PAL B/G/I (Europe, Australia and other 625-line countries).
- `tools/derivations.py`, `tools/derivations_pal.py`: recompute every derived number and test it against the value printed in the text (also listed in each document, Appendix D.1). `--test` runs only the tests.
- `tools/check_archive.py`: checks Internet Archive copies of the sources and fingerprints saved PDFs (Appendix D.2).

The Markdown files are the master copies; the PDFs are for reading and printing. Neither document depends on any other file in this repository.

## Licence

- Documents (text, tables and figures): Creative Commons Attribution 4.0 International (CC BY 4.0), <https://creativecommons.org/licenses/by/4.0/>. See `LICENSE-docs.md`.
- Programs in `tools/`: MIT licence. See `tools/LICENSE`.
