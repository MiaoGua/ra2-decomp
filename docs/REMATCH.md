# Functions to re-match

These functions match only through a construct the rules do not allow, one that exists to
steer the compiler: a dead local, a statement with no effect, a constant test, an empty
block, or a helper or forwarder with no evidence that the original had it. Each one needs a
natural form that matches before the construct can go, and each stays matched with the
construct until then.

Verdicts:
- **FORCING**: without the construct the function itself no longer matches. The score is
  the checker's result after removal (our bytes / original bytes).
- **SIDE-EFFECT**: without the construct the function still matches, but the functions
  listed stop matching.

| address | function | file | construct | verdict |
|---|---|---|---|---|
| 0x0051D0D0 | InfantryClass::Scatter | src/infantry.cpp | single-use helper `Cell_Fraction` (evidence: none) | FORCING 82.8% (1562/1568) |
| 0x00552D60 | LoadProgressMgr::Draw | src/ldprgmgr.cpp | single-use helper `Background_Name` (evidence: none) | FORCING 18.0% (5460/5010), also suppresses 0x005541C0 and 0x00554280 |
| 0x00533FD0 | Allocate_Surfaces | src/init.cpp | wrapper used several times in one function `System_Memory_Flag` (evidence: none) | FORCING 57.8% (1133/1137) |
| 0x00789B60 | Create_WOL_Game (WOL create-game dialog) | src/wonline.cpp | one `bool test` reused in seven split comparisons (`test = cond; if (test)`): `Options.ScreenWidth >= 1024`, `== IDCANCEL`, `g_MaxPlayers < 2`, `result == 0x800401F8`, `result != 0`, `index < 0`, `window != NULL` (evidence: none) | FORCING 99.8% (2312/2312) without any one of the seven |

FORCING 4, SIDE-EFFECT 0.
