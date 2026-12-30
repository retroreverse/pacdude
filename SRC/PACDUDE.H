/***************************************************************************
 *                                                                         *
 *   PACDUDE.H                                                             *
 *                                                                         *
 *   Pacdude 3.01-2: records, shared variables and routines.               *
 *                                                                         *
 ***************************************************************************/

#define ROWS       17          /* rows of the maze                         */
#define COLS       45          /* columns of the maze                      */
#define GHOSTS     4           /* ghosts of a player                       */
#define TXTSIZ     2050        /* room for the text of the maze            */

                               /* what a maze square holds:                */
#define WALL       '0'         /*   wall                                   */
#define DOT        '1'         /*   dot                                    */
#define EMPTY      '2'         /*   nothing                                */
#define PILL       '3'         /*   power pill                             */
#define OPENED     '4'         /*   Pacdude, mouth open                    */
#define CLOSED     '5'         /*   Pacdude, mouth closed                  */
#define FRUIT      '6'         /*   fruit                                  */

                               /* characters on the screen:                */
#define GHOST      0x99        /*   ghost                                  */
#define SCARED     0xEA        /*   ghost that can be eaten                */
#define EATEN      0xEC        /*   ghost on its way home                  */
#define CHERRY     0xF4        /*   fruit                                  */

struct player {                /* one player's game                        */
     int x,y;                  /*   position on the screen                 */
     int dx,dy;                /*   direction                              */
     int wantdx,wantdy;        /*   direction asked for by the last key    */
     long score;               /*   score                                  */
     long shown;               /*   score that is on the screen            */
     int dying;                /*   steps left of the death scene          */
     int dots;                 /*   dots and pills eaten in this level     */
     int level;                /*   level                                  */
     int lives;                /*   lives, this one included               */
     int scnlen;               /*   the account's own screen length        */
     int chain;                /*   ghosts eaten since the last pill       */
     int mouth;                /*   0 open, 1 closed                       */
     int fruit;                /*   moves in this level, times the fruit   */
     int wait;                 /*   moves since the score was shown        */
     int playing;              /*   1 while a game runs                    */
     char maze[ROWS][COLS];    /*   the squares of the maze                */
     int pos;                  /*   drawing: place in the maze's text      */
     int col,row;              /*   drawing: column in maze, screen row    */
     int state;                /*   0 clear, 1 draw the maze, 2 play       */
     int start;                /*   1 new game, 2 next level               */
     int pending;              /*   status codes not yet handled           */
     int ticks;                /*   timer ticks since the last move        */
};

struct ghosts {                /* the ghosts of one player                 */
     int x[GHOSTS],y[GHOSTS];  /*   positions on the screen                */
     int dx[GHOSTS],dy[GHOSTS];     /*   directions                        */
     int wait[GHOSTS];         /*   moves left in the pen                  */
     int glyph[GHOSTS];        /*   character on the screen                */
     int scared[GHOSTS];       /*   moves left during which it is scared   */
     int eaten[GHOSTS];        /*   1 on its way home                      */
     int turn;                 /*   whose move it is, above 3 Pacdude's    */
};

struct hiscore {               /* record of MJWPACHI.DAT                   */
     char userid[30];          /*   key 0                                  */
     long score;               /*   key 1                                  */
     char spare[6];
};

struct demorec {               /* record of the generic database           */
     char userid[30];
     char name[25];
     int days;                 /*   days the demo has run                  */
     int registered;           /*   1 once the module was registered       */
};

extern int fading[];           /* PACDATA.C                                */
extern long bonus[];
extern char legend[][2];
extern int left,top,legends;
extern char tile[7][20];
extern char mouths[4];
extern FILE *pacmsg;
extern BTVFILE *pacbtv;
extern struct player *plr;
extern char mazetxt[TXTSIZ];
extern struct ghosts *allghosts;
extern struct ghosts *gh;
extern struct hiscore hisc;
extern unsigned perblock;
extern struct player **blocks;
extern long spare;

extern struct demorec demorec; /* PACLIB.C                                 */
extern char demokey[25];
extern int regstat;
extern int ripon[256];
extern char ripnum[1300][3];

void setsizes(void);           /* PACDATA.C                                */

void regcheck(char *name,int days,long factor,long divisor,long addend,
              char *key,char *activation);                  /* PACLIB.C    */
void countday(void);
void chkolder(char *mdfname);
BTVFILE *opendata(char *path,char *name,int length);
void ripsend(char *text);
int ripison(void);
void ripoff(void);
void initrip(void);
void ripreset(void);
void ripwindow(int x0,int y0,int x1,int y1,int size);
void ripview(int x0,int y0,int x1,int y1);
void ripkill(void);
void ripbutton(int x0,int y0,int x1,int y1,char *label,char *command);
void ripstyle(int style,int color);
void riprect(int x0,int y0,int x1,int y1);
void ripbar(int x0,int y0,int x1,int y1);
void ripmove(int x,int y);
void riptext(char *text);
void ripfont(int font,int direction,int size);
void ripcolor(int color);
void addbutton(char *text);
void clrbuttons(void);
void fillbuttons(void);
void ripquery(char *text);
