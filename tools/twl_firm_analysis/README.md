# TWL_FIRM static analysis helpers (EQ-7a)

Small read-only scripts that parse a TWL_FIRM image dumped from the owner's own console (not in this repository, never
commit it): `parse_firm.py <firm>` (FIRM header and sections), `ncch_info.py <firm>` (TwlBg NCCH header, exheader, kernel
capabilities; writes `twlbg.cxi` into the current directory), `code_extract.py` (decompresses the ExeFS `.code`, backward
LZ, to `twlbg_code.bin`), `caps.py` (interrupt and SVC lists). Run each in an empty working directory with `python3 -I`.
