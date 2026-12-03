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

FORCING 0, SIDE-EFFECT 0.
