# Bugs in the original game

All seven are visible in the machine code.

1. **Poolshark never learns** (`415d:010a`) [live]. Its "has the target moved?" check compares the target's old position with *its own* position. It therefore starts afresh every turn. In a test match it fired 12 shots at the same angles, 71° and 108°.
2. **Poolshark corrects one way only** (`415d:0241`) [live, function called on its own]. It compares its own x position with itself, so the correction is always +1°. Bug 1 then discards even that.
3. **Obstacle check looks the wrong way** (`2276:0286`) [live]. Computer players choose the weapon before turning the barrel, so the check uses the angle and power of the *previous* shot.
4. **Cyborg can ignore the wind** (`24c8:046a`) [live]. If its first attempt as Shooter chose the same target, the wind calculation is skipped, even with a hill in the way. It then fired at 161° and power 1000 whatever the wind.
5. **MIRV and Death's Head split unevenly.** Warheads are numbered from −3 instead of −2 (MIRV) and −5 instead of −4 (Death's Head). MIRV sends 3 left, 1 straight on and 1 right [live]. Death's Head sends 5 left, 1 straight on and 3 right [live].
6. **Wind is misjudged when pixels are not square** (`2e50:05e9`) [live]. The routine that calculates the exact power multiplies the wind by `s`, but real shots feel the full wind. In 360×480 it therefore allows for only 55% of the wind. Without wind its shots were exact to about 2 pixels. With wind 150 at 75° they passed 8 and 13 pixels from the target. Every computer type that uses this calculation is affected, in 360×480, 320×400 and 320×480.
7. **Moron buys the wrong things** (`3bf9:0165`) [live]. The function that picks a random item by weight returns the *next* item in the list. So every weight applies to the item after the intended one. A Moron never buys Missiles, its most likely purchase on paper, and buys Baby Nukes instead. 1,920 purchases with random seeds fitted the shifted weights closely and the intended ones not at all.
