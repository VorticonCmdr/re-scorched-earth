# Bugs in the original game

All are visible in the machine code. **[live]** marks those that were also seen in the running game. "Effect inferred" means that the faulty code is certain, but what players notice is a conclusion.

## Computer players and warheads

1. **Poolshark never learns** (`415d:010a`) [live]. Its "has the target moved?" check compares the target's old position with *its own* position. It therefore starts afresh every turn. In a test match it fired 12 shots at the same angles, 71° and 108°.
2. **Poolshark corrects one way only** (`415d:0241`) [live, function called on its own]. It compares its own x position with itself, so the correction is always +1°. Bug 1 then discards even that.
3. **Obstacle check looks the wrong way** (`2276:0286`) [live]. Computer players choose the weapon before turning the barrel, so the check uses the angle and power of the *previous* shot.
4. **Cyborg can ignore the wind** (`24c8:046a`) [live]. If its first attempt as Shooter chose the same target, the wind calculation is skipped, even with a hill in the way. It then fired at 161° and power 1000 whatever the wind.
5. **MIRV and Death's Head split unevenly.** Warheads are numbered from −3 instead of −2 (MIRV) and −5 instead of −4 (Death's Head). MIRV sends 3 left, 1 straight on and 1 right [live]. Death's Head sends 5 left, 1 straight on and 3 right [live].
6. **Wind is misjudged when pixels are not square** (`2e50:05e9`) [live]. The routine that calculates the exact power multiplies the wind by `s`, but real shots feel the full wind. In 360×480 it therefore allows for only 55% of the wind. Without wind its shots were exact to about 2 pixels. With wind 150 at 75° they passed 8 and 13 pixels from the target. Every computer type that uses this calculation is affected, in 360×480, 320×400 and 320×480.
7. **Moron buys the wrong things** (`3bf9:0165`) [live]. The function that picks a random item by weight returns the *next* item in the list. So every weight applies to the item after the intended one. A Moron never buys Missiles, its most likely purchase on paper, and buys Baby Nukes instead. 1,920 purchases with random seeds fitted the shifted weights closely and the intended ones not at all.
8. **Computers destroy themselves in Simultaneous mode** (`4249:0531`) [live]. The step towards the wanted power is calculated as `power − wanted` and then added, so it goes the wrong way. The power runs to 0 or to the maximum, and the computer fires with that. In a test, both computers wanted between 291 and 495, counted down from 200 to 0 and fired; tanks blew themselves up. Normal turns do it right (`21b5:035e`).
9. **The obstacle check looks downwards** (`2276:00a5`). The line to check ends at `y + 1000*sin(angle)`, but y grows downwards on the screen. So it follows the mirror image of the barrel, into the ground. This comes on top of bug 3. On flat ground the computer then often picks a Baby Missile (effect inferred).
10. **Computers do not know their team in Simultaneous mode.** Only the normal turn (`21b5:0003`) marks team mates and the player as "not a target". Computers may therefore aim at team mates or themselves (effect inferred).

## Settings without effect or with side effects

11. **Bumpiness, Slope, Flatten Peaks and Random Land do nothing** (`323a:0a68`) [live]. The land always uses 20, 20 and off, set in `323a:0b6b`. No code copies `LAND1`, `LAND2` or `FLATLAND` there. With both values at 0 and Flatten Peaks on, the game still drew steep mountains.
12. **Meteors ignore Hostile Environment** (`3581:03f1`). A meteor hits a tank like a Baby Nuke, whatever the setting. Only lightning checks it.
13. **Invisible shots stay invisible** (`44ed:1870`). Choosing the Invisible bomb icon sets the flag `5f38:514e`, and nothing clears it. After New Game shots stay invisible until the program is restarted.
14. **New comment files are ignored after the first comment** (`2144:02c7`). They are loaded only once.
15. **The System Menu brings back an old flight sound setting** (`4891:01e8`). It remembers the setting only the first time it is opened.
16. **Bios Keyboard off can kill the keyboard** (`31e6:03f3`, effect inferred). The game's own keyboard interrupt is installed only at start. If Bios Keyboard was on then, nothing feeds the other key reader. With a PS/2 mouse it is always on at start.
17. **Wrong names are accepted in the settings file** (`22a5:1025`, `22a5:10c4`). `PLAY_MODE=None` gives a mode without a round loop, `PLAY_ORDER=Sequential` an order that does not exist.

## Weapons and guidance

18. **Ballistic Guidance ruins the shot** (`38b5:1095`) [live]. Same mistake as bug 8. With a needed power of 705 and a start at 745, the power went up: 760, 775, 790 … 835. With a start at 665 it ran to 0 and the tank blew itself up. The item is right only if the power already was.
19. **Horz Guidance fails while the shot is rising** (`4bac:022c`). The check for a clear path gets the wrong direction, so without wrap-around walls the path always counts as blocked.
20. **Horz Guidance with wrap-around walls explodes too early** (`4bac:01b7`). The direction has the opposite sign to the one the steering expects.
21. **Warheads never tunnel** (`2a4a:08f6`). Warheads of MIRV and Death's Head and the later hops of LeapFrog are wrongly treated as guided. They explode on contact, even without a trigger.
22. **Repeated explosions in a cavern** (`2a4a:1465`). With no walls or wrap-around walls, a shot above the top row explodes again at every pixel of that step.

## Turns, keys and rankings

23. **The E key wastes shields** (`38b5:041f`) [live]. It uses up another shield even if the same one is full. The manual says this cannot happen. The Tank Control Panel and the Inventory do it right.
24. **Ties are never found** (`3a16:0c71`, `4a4c:0de6`). The comparison never says "equal". Two equal players do not share a place, and the lower player number wins.
25. **Key 0 cannot choose tank 10** (`1a69:0002`). The manual says 0 stands for 10. The code calculates −1, which matches no tank.
26. **A retreat in Simultaneous mode erases the bars of player 4** (`3ef5:0580`), whoever retreats.
27. **Invisible fuel button at 320 wide** (`38b5:0c2c`). The fuel field is not drawn there, but clicking the left part of "Max" starts moving the tank.
28. **Inventory clicks are up to 3 pixels off** (`4755:06e6`) unless there are exactly 4 columns.
29. **A click above or below a dialog can start moving it** (`4f19:05df`). The strip for moving checks x but not y.

## Timing

30. **Pauses are far too short** (`1000:9af6`, `4b59:0063`) [live]. Borland's `delay` expects the normal timer rate, but the game runs the timer 200 times faster. `delay(15)` lasted only 0.3 to 0.5 ms. By calculation `delay(100)` lasts about 0.6 ms. A beep of "40 ms" is only a click.
31. **The DOS clock runs slightly slow** (`4b59:0014`). The old handler is called every 201 ticks instead of 200. By calculation that is about 10 seconds per hour.

## Graphics

32. **Traces turn black after a round with the black sky** (`42c2:0a79`). Colours 110–119 are not stored in the second palette, so the first explosion restores them as black, until the program is restarted.
33. **Double quotes are invisible** (`5571:0180`). The character has width 0. One line of `TALK1.CFG` contains them.
34. **Clouds get a pale lower edge** (`42c2:1658`). The shade can go one step too far. Only possible in 320x400 and 320x480.
35. **Stars without memory** (`42c2:03a1`). If there is no memory for the sky, this sky writes through an empty pointer. The others switch to Plain.
36. **Key symbols are measured too narrow** (`5589:0b87`), so texts with `@` are not placed exactly.
37. **The melting death effect clears dirt on the right only** (`352c:0092`).

## Found while porting

38. **The arrow keys do nothing in the Sell window** (`40f5:0303`). The window looks for the codes 48h and 50h, which are the letters H and P there. The arrows send 148h and 150h, and a dialog turns capital letters into small ones before it looks. So only the mouse and the letter of the field change the amount.
39. **Shooter reads a list that it has not filled** (`420d:007e`). To choose between several enemies it looks up "is the line clear?" with the wrong number, and may find leftovers of the stack. A 0 there makes it skip an enemy.
40. **Shooter can think forever** (`420d:007e`). If the calculated power is exactly 0, the loop tries the same angle again without end. Seen only with invented positions.
41. **Simultaneous mode without computer players crashes** (`4249:03d6`). When the last computer player dies while two humans live, the program goes on with the number in front of its list, and with a count of -1. Depending on that number it calls a wrong address. Seen in the emulated original in a round of two humans against a Cyborg: the program ran into foreign memory.
42. **Chooser can crash the game with erratic walls** (`2132:00f0`). While the walls bounce it plays as Poolshark, and keeps to that as long as its target lives. If the walls have changed by its next turn and no longer bounce, Poolshark hands over to Shooter. Shooter clears the field with the method in use (`420d:01ca`), but after the shot Chooser calls through that field without a check. The call goes to the address in interrupt vector 3. Seen in the emulated original in a round with erratic walls: the program ran into foreign memory. What DOS does after that is inferred.
43. **Morons hardly shoot in simultaneous mode** (`4249:03d6`). A computer player chooses a new aim at each step until it has a target. A Moron never has one, so angle and power rarely reach what it wants. In the emulated original ten Morons did not fire once in 18 seconds.
