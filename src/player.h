/* player.h -- the Player and Team classes. The class names are the original
 * ones (type information in the shipped program); the member names are not. */
#include "bigint.h"

struct Shield {                         /* 0x10 bytes */
    int  kind;
    int  max_energy;                    /* +0x02 */
    int  field_04;
    int  red, green, blue;              /* +0x06 */
    int  flags;                         /* +0x0c */
    int  item;                          /* +0x0e */
};

class Player;
struct AiType {                         /* 0x10 bytes */
    char *name;
    void (*buy)(Player *p);
    void (*aim)(Player *p);
    void (*after_shot)(int x, int y);
};

class Player {                          /* 0xca bytes */
public:
    int  tank_type;                     /* +0x00 */
    int  barrel_length;                 /* +0x02 */
    int  turret_dx, turret_dy;          /* +0x04 */
    int  half_width;                    /* +0x08 */
    int  height;                        /* +0x0a */
    int  parachute_open;                /* +0x0c */
    int  x, y;                          /* +0x0e */
    int  barrel_x, barrel_y;            /* +0x12 */
    int  weapon;                        /* +0x16 */
    int  alive;                         /* +0x18 */
    int  color;                         /* +0x1a */
    int  red, green, blue;              /* +0x1c */
    int  computer_type;                 /* +0x22 */
    int  type_hidden;                   /* +0x24 */
    int  field_26;
    int  parachute_ready;               /* +0x28 */
    int  trigger_on;                    /* +0x2a */
    int  parachute_threshold;           /* +0x2c */
    int  shots_in_flight;               /* +0x2e */
    int  team;                          /* +0x30 */
    int  aim_angle, aim_power, aim_weapon;      /* +0x32 */
    int  shots_at_target;               /* +0x38 */
    int  target_x, target_y;            /* +0x3a */
    char _p3e[0x14];
    int  grudge_game[10];               /* +0x52 */
    int  grudge_round[10];              /* +0x66 */
    int  not_a_target[10];              /* +0x7a */
    AiType *ai_method;                  /* +0x8e */
    int  angle;                         /* +0x92 */
    int  facing;                        /* +0x94 */
    int  shield_energy;                 /* +0x96 */
    int  mag_charge;                    /* +0x98 */
    int  guidance;                      /* +0x9a */
    int  max_power;                     /* +0x9c */
    int  power;                         /* +0x9e */
    int  index;                         /* +0xa0 */
    long health;                        /* +0xa2 */
    long max_health;                    /* +0xa6 */
    int  fuel;                          /* +0xaa */
    int  rounds_won;                    /* +0xac */
    Player *target;                     /* +0xae */
    int  *inventory;                    /* +0xb2 */
    char *name;                         /* +0xb6 */
    BigInt score;                       /* +0xba */
    BigInt cash;                        /* +0xbe */
    BigInt interest;                    /* +0xc2 */
    Shield *shield;                     /* +0xc6 */

    Player();                           /* 3a16:0005 */
    ~Player();                          /* 3a16:00a3 */
    Player &operator=(const Player &src);       /* 3a16:0146 */
    BigInt get_score();                 /* 3a16:0819 */
};

class Team {                            /* 0x16 bytes */
public:
    int  members;                       /* +0x00 */
    int  kind;                          /* +0x02: 2 = Corporate, 3 = Vicious */
    int  rounds;                        /* +0x04: rounds won */
    char *name;                         /* +0x06 */
    BigInt score;                       /* +0x0a */
    BigInt cash;                        /* +0x0e */
    BigInt interest;                    /* +0x12 */

    Team();                             /* 4a4c:0961 */
    ~Team();                            /* 4a4c:09e2 */
    BigInt get_score();                 /* 4a4c:0c02 */
};
