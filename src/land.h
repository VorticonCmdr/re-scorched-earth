/* land.h -- the landscape classes (323a and 3c44). The class names are the
 * original ones: they are in the type information of the shipped program. */
class LandGenerator {
public:                                 /* +0x00: vtable */
    int  ceiling;                       /* +0x02: 1 = the land hangs from the top */
    int  bottom;                        /* +0x04 */
    int  top;                           /* +0x06 */
    int  direction;                     /* +0x08: 1 or -1 */

    LandGenerator();                                                /* 323a:07f5 */
    virtual void draw(int left, int bottom, int right, int top) = 0;
    virtual int is_file() = 0;
    virtual char *get_name() = 0;
    void paint(int left, int bottom, int right, int top);       /* 323a:083f */
    void draw_column(int x, int y);                             /* 323a:0980 */
};

class DefaultLand : public LandGenerator {
public:
    int  bumpiness;                     /* +0x0a: LAND1 */
    int  steepness;                     /* +0x0c: LAND2 */
    int  flat;                          /* +0x0e: FLATLAND */

    DefaultLand();                                               /* 323a:0b6b */
    virtual void draw(int left, int bottom, int right, int top);        /* 323a:0a68 */
    virtual int is_file() { return 0; }                         /* 323a:0dca */
    virtual char *get_name() { return 0; }                      /* 323a:0dde */
};

class ScannedMountain : public LandGenerator {
public:
    char *file_name;                    /* +0x0a: the .MTN file */

    ScannedMountain() { file_name = 0; }
    ~ScannedMountain();                                             /* 3c44:061e */
    virtual void draw(int left, int bottom, int right, int top);        /* 3c44:0004 */
    virtual int is_file() { return 1; }                         /* 323a:0d62 */
    virtual char *get_name() { return file_name; }              /* 323a:0d77 */
    void set_file(char *name);                                  /* 3c44:056a */
    void choose_random();                                       /* 3c44:05d6 */
};
