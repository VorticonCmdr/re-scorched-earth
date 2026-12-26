/* quote.c -- the random end-of-game quotation (Ghidra segment 3bf3).
 *
 *     BCC -c -ml -N -v quote.c         (-N on)
 *
 * random_quote (3bf3:000b): pick one of 15 quotations; store its number through
 * `out` if non-null; return the far pointer to the quotation text.
 * quote_author (3bf3:0044): return the far pointer to quotation n's author.
 */

struct quoterec {
    char far *text;             /* +0x00 */
    char far *author;           /* +0x04 (entry stride is 8) */
};


struct quoterec g_quotes[15] = {        /* 0x5864 */
    { "There's many a boy here today who looks on war as all glory,\nbut, boys, it is all hell.", "Gen. William T. Sherman" },
    { "The essence of war is violence.  Moderation in war is imbecility.", "Fisher" },
    { "War is the science of destruction.", "John Abbott" },
    { "Providence is always on the side of the big battalions.", "Sevigne" },
    { "War is a matter of vital importance to the State; the province of\nlife or death; the road to survival or ruin.  It is mandatory that\nit be throughly studied.", "Sun Tzu" },
    { "War should be the only study of a prince.  He should consider\npeace only as a breathing-time, which gives him leisure to\ncontrive, and furnishes as ability to execute, military plans.", "Macchiavelli" },
    { "Not with dreams but with blood and iron,\nShall a nation be moulded at last.", "Swinburne" },
    { "No one can guarantee success in war, but only deserve it.", "Winston Churchill" },
    { "The grim fact is that we prepare for war like precocious giants\nand for peace like retarded pygmies.", "Lester Pearson" },
    { "We cannot live by power, and a culture that seeks to live\nby it becomes brutal and sterile.  But we can die without it.", "Max Lerner" },
    { "No man is wise enough, nor good enough to be trusted with\nunlimited power.", "Charles Colton" },
    { "Nothing good ever comes of violence.", "Martin Luther" },
    { "Give me the money that has been spent in war, and ... I will\nclothe every man, woman and child in attire of which kings and\nqueens would be proud.", "Henry Richard" },
    { "That mad game the world so loves to play.", "Jonathon Swift" },
    { "Nearly all men can stand adversity, but if you want to test a man's\ncharacter, give him power.", "Abraham Lincoln" }
};
extern int random_below();          /* 2bf9:048b */

char far *random_quote(out)
int far *out;
{
    int n;

    n = random_below(15);
    if (out != 0)
        *out = n;
    return g_quotes[n].text;
}

/* quote_author (3bf3:0044): the author of quotation n. */
char far *quote_author(n)
int n;
{
    return g_quotes[n].author;
}
