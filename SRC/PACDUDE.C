/***************************************************************************
 *                                                                         *
 *   PACDUDE.C                                                             *
 *                                                                         *
 *   Pacdude 3.01-2 for Worldgroup, Majorware Inc.: the game.              *
 *                                                                         *
 *   A timer routine injects a CYCLE status code for every player that     *
 *   is due to move; stspac() then draws a piece of the maze or moves one  *
 *   ghost or Pacdude.  Keys come in through a character interceptor.      *
 *                                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "pacdude.h"
#include "mjwpacx.h"

void EXPORT init__pacdude(void);
int inppac(void);
void timer(void);
void stspac(void);
char keypac(int chan,int c);
void startgame(int chan,int how);
void showscore(int chan,int now);
void newgame(int chan);
void newlevel(int chan);
void placepac(int chan);
void placeghosts(int chan);
void hiscores(void);
void howto(void);
void showmsg(int msgnum);
void diestep(void);
int movepac(void);
void moveghost(void);
void collide(void);
void huppac(void);
void clspac(void);
struct player *player(int chan);

struct module pacmod={        /* module interface block                    */
     "",                      /*    name, from the .MDF file               */
     NULL,                    /*    log-on                                 */
     inppac,                  /*    input                                  */
     stspac,                  /*    status codes                           */
     NULL,                    /*    injoth                                 */
     NULL,                    /*    log-off                                */
     huppac,                  /*    hang-up                                */
     countday,                /*    midnight clean-up                      */
     NULL,                    /*    delete account                         */
     clspac                   /*    shut-down                              */
};

int pacstate=0;               /* module number                             */

#include "license.h"

void EXPORT
init__pacdude(void)           /* start-up                                  */
{
     int n;
     int i;
     int nblocks;

     stzcpy(pacmod.descrp,gmdnam("MJWPAC.MDF"),MNMSIZ);
     pacstate=register_module(&pacmod);
     pacmsg=opnmsg("MJWPACX.MCV");
     pacbtv=opnbtv("MJWPACHI.DAT",sizeof(struct hiscore));
     setmbk(pacmsg);
     regcheck(PRODUCT,DEMO_DAYS,LICENSE_FACTOR,LICENSE_DIVISOR,LICENSE_ADDEND,DEMO_KEY,
              stgopt(ACTIVATE));
     stzcpy(mazetxt,getmsg(MAZETXT),TXTSIZ-1);
     chkolder("MJSPAC.MDF");
     perblock=65535U/sizeof(struct player);
     nblocks=(nterms+1)/perblock;
     if ((nterms+1)%perblock) {
          nblocks++;
     }
     blocks=(struct player **)alcmem(nblocks*sizeof(struct player *));
     for (i=0 ; i < nblocks ; i++) {
          blocks[i]=(struct player *)alczer(perblock*sizeof(struct player));
     }
     allghosts=(struct ghosts *)alcmem(n=(nterms+1)*sizeof(struct ghosts));
     setmem(allghosts,n,0);
     strcpy(tile[0]," \0");
     strcpy(tile[1],"∙\0");
     strcpy(tile[2]," \0");
     strcpy(tile[3],spr("\x1B[5m%c\x1B[0;1;33m\0",'■'));
     strcpy(tile[4],"O\0");
     strcpy(tile[5],"o\0");
     strcpy(tile[6],spr("%c\0",CHERRY));
     setmem(mouths,3,0);
     strcpy(mouths,"Oo\0");
     setsizes();
     for (n=0 ; n < nterms ; n++) {
          player(n)->playing=0;
          player(n)->pending=0;
          player(n)->state=0;
          player(n)->ticks=0;
     }
     rtihdlr(timer);
}

int
inppac(void)                  /* input from the menu                       */
{
     plr=player(usrnum);
     setmbk(pacmsg);
     switch (usrptr->substt) {
     case 0:
          if (regstat == 3) {
               prf("Sorry, this demo is expired.\r");
               prf("Please ask your SYSOP how much you enjoy PACDUDE\r");
               prf("and to register this great game!\r");
               outprf(usrnum);
               return(0);
          }
          usrptr->flags|=NOINJO;
          showmsg(MAINMENU);
          prf("\rOption: ");
          outprf(usrnum);
          usrptr->substt=1;
          break;
     case 1:
          if (sameas(margv[0],"x")) {
               usrptr->flags&=~NOINJO;
               return(0);
          }
          else if (sameas(margv[0],"i")) {
               howto();
          }
          else if (sameas(margv[0],"h")) {
               hiscores();
          }
          else if (sameas(margv[0],"p")) {
               if (usrptr->baud < 2400) {
                    prfmsg(TOOSLOW);
                    outprf(usrnum);
               }
               else if (hasmkey(PLAYKEY)) {
                    plr->scnlen=uacoff(usrnum)->scnbrk;
                    uacoff(usrnum)->scnbrk=2;
                    rstrxf();
                    uacoff(usrnum)->scnbrk=plr->scnlen;
                    btucmd(usrnum,"[");
                    startgame(usrnum,1);
                    usrptr->substt=2;       /* Original: 1 again below */
               }
               else {
                    prfmsg(NOKEY);
                    outprf(usrnum);
               }
          }
          else {
               showmsg(MAINMENU);
               prf("Option: ");
               outprf(usrnum);
          }
          usrptr->substt=1;
          break;
     case 2:
          usrptr->substt=1;
          break;
     }
     return(1);
}

void
timer(void)                   /* timer tick: whose move is due?            */
{
     int i;

     for (i=0 ; i < nterms ; i++) {
          plr=player(i);
          if (plr->playing == 1 && plr->pending == 0) {
               plr->ticks++;
               if ((usroff(i)->baud < 2401 && plr->ticks > 4)
                || (usroff(i)->baud > 2400 && plr->ticks > 2)) {
                    chiinj(i,CYCLE);
                    plr->pending++;
                    plr->ticks=0;
               }
               chiinj(i,CYCLE);
               plr->pending++;
          }
     }
}

void
stspac(void)                  /* status codes: draw the maze, or one move  */
{
     int n;
     int i;

     plr=player(usrnum);
     gh=&allghosts[usrnum];
     if (status == CYCLE && plr->playing == 1) {
          plr->pending--;
          switch (plr->state) {
          case 0:
               btuech(usrnum,0);
               btuchi(usrnum,keypac);
               setmem(plr->maze,sizeof(plr->maze),WALL);
               plr->pos=0;
               btuxmt(usrnum,"\x1B[2J");
               btuxmt(usrnum,"\x1B[0;1;37;40m");
               btuxmt(usrnum,"\x1B[4;20H");
               plr->row=top;
               plr->col=0;
               plr->state=1;
               break;
          case 1:
               for (n=0 ; n < 5 ; n++) {
                    if (mazetxt[plr->pos] == '\r') {
                         plr->row++;
                         plr->col=0;
                         btuxmt(usrnum,spr("\x1B[%d;20H",plr->row));
                    }
                    else {
                         for (i=0 ; i < legends ; i++) {
                              if (legend[i][0] == mazetxt[plr->pos]) {
                                   plr->maze[plr->row-top][plr->col]=legend[i][1];
                                   i=legends;
                                   plr->col++;
                              }
                         }
                         btuxmt(usrnum,spr("%c",mazetxt[player(usrnum)->pos]));
                    }
                    plr->pos++;
                    if (mazetxt[player(usrnum)->pos] == '\0' || plr->pos > 2048) {
                         plr->fruit=0;
                         btuxmt(usrnum,"\x1B[3;20HScore:");
                         setbtv(pacbtv);
                         if (qhibtv(1)) {
                              gcrbtv(&hisc,1);
                              btuxmt(usrnum,spr("\x1B[3;35HHigh: %s  %ld",hisc.userid,hisc.score));
                         }
                         btuxmt(usrnum,"\x1B[6;5HQ=QUIT");
                         if (plr->start == 1) {
                              newgame(usrnum);
                         }
                         else if (plr->start == 2) {
                              newlevel(usrnum);
                              placepac(usrnum);
                              placeghosts(usrnum);
                              showscore(usrnum,1);
                         }
                         plr->state=2;
                         n=5;
                    }
               }
               break;
          case 2:
               if (plr->dying > 0) {
                    diestep();
               }
               else {
                    gh->turn++;
                    if (gh->turn > 3) {
                         movepac();
                    }
                    else {
                         moveghost();
                    }
               }
               if (plr->dying == 0) {
                    collide();
               }
               break;
          }
     }
     else {
          dfsthn();
     }
}

char
keypac(int chan,int c)        /* key pressed during a game                 */
{
     struct player *p;

     p=player(chan);
     if (c == '6') {
          p->wantdx=1;
          p->wantdy=0;
     }
     else if (c == '4') {
          p->wantdx=-1;
          p->wantdy=0;
     }
     else if (c == '2') {
          p->wantdx=0;
          p->wantdy=1;
     }
     else if (c == '8') {
          p->wantdx=0;
          p->wantdy=-1;
     }
     else if (c == 'p' || c == 'P') {
          if (p->lives == 0) {
               startgame(chan,1);
          }
     }
     else if (c == 'q' || c == 'Q') {
          p->playing=0;
          p->pending=0;
          p->state=0;
          btuech(chan,1);
          btuchi(chan,NULL);
          btuxmt(chan,"\x1B[2J");
          btuxmt(chan,"Push enter to continue.");
     }
     return(0);
}

void
startgame(int chan,int how)   /* start a game (1) or a level (2)           */
{
     player(chan)->state=0;
     player(chan)->start=how;
     player(chan)->playing=1;
}

void
showscore(int chan,int now)   /* show the score, now or every sixth time   */
{
     plr=player(chan);
     if (plr->shown != plr->score) {
          plr->wait++;
          if (now == 1) {
               plr->wait=10;
          }
          if (plr->wait > 5) {
               btuxmt(chan,spr("\x1B[3;27H%s",spr("%ld",plr->score)));
               plr->shown=plr->score;
               plr->wait=0;
               return;
          }
     }
     btuxmt(chan,"\x1B[H");
}

void
newgame(int chan)             /* score, lives and level of a new game      */
{
     plr=player(chan);
     plr->score=0L;
     plr->shown=0L;
     plr->wait=0;
     plr->lives=3;
     plr->level=1;
     newlevel(chan);
     placepac(chan);
     placeghosts(chan);
     showscore(chan,1);
}

void
newlevel(int chan)            /* start of a level                          */
{
     plr=player(chan);
     plr->dots=0;
     placepac(chan);
     placeghosts(chan);
     showscore(chan,1);
}

void
placepac(int chan)            /* put Pacdude at his starting place         */
{
     plr=player(chan);
     plr->mouth=0;
     plr->x=left+22;
     plr->y=top+13;
     plr->dx=-1;
     plr->dy=0;
     plr->wantdx=0;
     plr->wantdy=0;
     plr->chain=0;
     plr->dying=0;
     btuxmt(chan,spr("\x1B[21;21HGuys left: %d\x1B[21;51HLevel: %d",plr->lives-1,plr->level));
}

void
placeghosts(int chan)         /* three ghosts in the pen, one outside      */
{
     int i;

     gh=&allghosts[chan];
     gh->turn=-1;
     for (i=0 ; i < 3 ; i++) {
          gh->x[i]=i*2+left+19;
          gh->y[i]=top+8;
          gh->dx[i]=0;
          gh->dy[i]=0;
          gh->wait[i]=(i+1)*10;
          gh->glyph[i]=GHOST;
          gh->scared[i]=0;
          gh->eaten[i]=0;
          btuxmt(chan,spr("\x1B[%d;%dH%c",gh->y[i],gh->x[i],GHOST));
     }
     gh->x[3]=left+20;
     gh->y[3]=top+6;
     gh->dx[3]=-1;
     gh->dy[3]=0;
     gh->wait[3]=0;
     gh->glyph[3]=GHOST;
     gh->turn=0;
     gh->scared[3]=0;
     gh->eaten[3]=0;
     btuxmt(chan,spr("\x1B[%d;%dH%c",gh->y[3],gh->x[3],GHOST));
}

void
hiscores(void)                /* list the high scores                      */
{
     int n;

     setbtv(pacbtv);
     if (qhibtv(1)) {
          showmsg(HISCORES);
          n=0;
          do {
               gcrbtv(&hisc,1);
               n++;
               prf("%2d.  %-30s   %-8s\r",n,hisc.userid,spr("%ld",hisc.score));
          } while (qprbtv() && n < 11);
     }
     else {
          prf("\rNo high scores yet.\r");
     }
     prf("\r\rHit Enter...");
     outprf(usrnum);
     usrptr->substt=2;
}

void
howto(void)                   /* show the instructions                     */
{
     showmsg(HOWTO);
     prf("\r\rHit Enter...");
     outprf(usrnum);
     usrptr->substt=2;
}

void
showmsg(int msgnum)           /* send a text of the message file           */
{
     setmbk(pacmsg);
     prfmsg(msgnum);
     outprf(usrnum);
}

void
diestep(void)                 /* Pacdude dies; next life or end of game    */
{
     plr->dying--;
     btuxmt(usrnum,spr("\x1B[%d;%dH%c",plr->y,plr->x,fading[plr->dying]));
     plr->lives--;
     plr->maze[plr->y-top][plr->x-left]=EMPTY;
     btuxmt(usrnum,spr("\x1B[%d;%dH%c",plr->y,plr->x,' '));
     if (plr->lives == 0) {
          plr->playing=0;
          plr->pending=0;
          plr->state=0;
          btuxmt(usrnum,"\x1B[21;38HGAME OVER");
          btuxmt(usrnum,"\x1B[8;5HP=PLAY AGAIN\x1B[H");
          setbtv(pacbtv);
          if (qeqbtv(uacoff(usrnum)->userid,0)) {
               gcrbtv(&hisc,0);
               if (plr->score > hisc.score) {
                    strncpy(hisc.userid,uacoff(usrnum)->userid,UIDSIZ);
                    hisc.score=plr->score;
                    updbtv(&hisc);
               }
          }
          else {
               strncpy(hisc.userid,uacoff(usrnum)->userid,UIDSIZ);
               hisc.score=plr->score;
               insbtv(&hisc);
          }
     }
     else {
          placepac(usrnum);
          placeghosts(usrnum);
     }
}

int
movepac(void)                 /* Pacdude's move                            */
{
     int oldy,oldx,x,y;
     int i;

     if (plr->wantdx != 0 || plr->wantdy != 0) {
          if (plr->maze[plr->y-top+plr->wantdy][plr->x-left+plr->wantdx] != WALL) {
               plr->dx=plr->wantdx;
               plr->dy=plr->wantdy;
               plr->wantdx=0;
               plr->wantdy=0;
          }
     }
     if (plr->maze[plr->y-top+plr->dy][plr->x-left+plr->dx] != WALL) {
          plr->maze[plr->y-top][plr->x-left]=2;     /* Original: 2, not '2' */
          plr->x=plr->dx+plr->x;
          plr->y=plr->y+plr->dy;
          if (plr->maze[plr->y-top][plr->x-left] == DOT) {
               plr->score=plr->score+10;
               plr->dots++;
          }
          else if (plr->maze[plr->y-top][plr->x-left] == PILL) {
               plr->score=plr->score+50;
               plr->dots++;
               plr->chain=0;
               for (i=0 ; i < GHOSTS ; i++) {
                    if (gh->eaten[i] == 0) {
                         gh->glyph[i]=SCARED;
                         gh->scared[i]=40-plr->level*3;
                         if (gh->scared[i] < 2) {
                              gh->scared[i]=2;
                         }
                         gh->dx[i]=-gh->dx[i];
                         gh->dy[i]=-gh->dy[i];
                    }
               }
          }
          x=plr->x;
          y=plr->y;
          oldx=x-plr->dx;
          oldy=y-plr->dy;
          plr->mouth++;
          if (plr->mouth > 1) {
               plr->mouth=0;
          }
          if (plr->dx == -1) {
               btuxmt(usrnum,spr("\x1B[%d;%dH%c%c",y,x,mouths[plr->mouth],' '));
          }
          else if (plr->dx == 1) {
               btuxmt(usrnum,spr("\x1B[%d;%dH%c%c",oldy,oldx,' ',mouths[plr->mouth]));
          }
          if (plr->dy == -1) {
               btuxmt(usrnum,spr("\x1B[%d;%dH%c\x1B[D\x1B[B%c",y,x,mouths[plr->mouth],' '));
          }
          else if (plr->dy == 1) {
               btuxmt(usrnum,spr("\x1B[%d;%dH%c\x1B[D\x1B[A%c",y,x,mouths[plr->mouth],' '));
          }
          if (plr->mouth == 0) {
               plr->maze[plr->y-top][plr->x-left]=OPENED;
          }
          else {
               plr->maze[plr->y-top][plr->x-left]=CLOSED;
          }
          plr->fruit++;
          if (plr->fruit == 100) {
               btuxmt(usrnum,spr("\x1B[14;42H%c",CHERRY));
               plr->maze[14-top][42-left]=FRUIT;
          }
          else if (plr->fruit == 150) {
               btuxmt(usrnum,spr("\x1B[14;42H%c",' '));
               plr->maze[14-top][42-left]=EMPTY;
          }
          if (plr->x == 42 && plr->y == 14 && plr->fruit > 99 && plr->fruit < 150) {
               plr->score=plr->level*plr->level*100+plr->score;
               plr->fruit=151;
          }
          if (plr->dots == 231) {
               plr->level++;
               startgame(usrnum,2);
               return(1);
          }
     }
     else {
          showscore(usrnum,0);
     }
     gh->turn=-1;
     return(0);
}

void
moveghost(void)               /* the move of the ghost whose turn it is    */
{
     int i;
     int x,y,oldx,oldy;

     i=gh->turn;
     if (gh->wait[i] > 0) {
          gh->wait[i]--;
          if (gh->wait[i] == 0) {
               btuxmt(usrnum,spr("\x1B[%d;%dH ",gh->y[i],gh->x[i]));
               gh->y[i]=top+6;
               gh->dx[i]=-1;
          }
          else {
               showscore(usrnum,0);
          }
          return;
     }
     if (gh->scared[i] > 0) {
          gh->scared[i]--;
          if (gh->scared[i] < 1) {
               gh->scared[i]=0;
               gh->dx[i]=-gh->dx[i];
               gh->dy[i]=-gh->dy[i];
               gh->glyph[i]=GHOST;
          }
     }
     if (plr->maze[gh->y[i]-top+gh->dy[i]][gh->x[i]-left+gh->dx[i]] != WALL) {
          oldx=gh->x[i];
          oldy=gh->y[i];
          gh->x[i]=gh->x[i]+gh->dx[i];
          gh->y[i]=gh->y[i]+gh->dy[i];
          x=gh->x[i];
          y=gh->y[i];
          if (gh->dx[i] == -1) {
               btuxmt(usrnum,spr("\x1B[%d;%dH%c%s",y,x,gh->glyph[i],
                    tile[atol(spr("%c",plr->maze[gh->y[i]-top-gh->dy[i]][gh->x[i]-left-gh->dx[i]]))]));
          }
          else if (gh->dx[i] == 1) {
               btuxmt(usrnum,spr("\x1B[%d;%dH%s%c",oldy,oldx,
                    tile[atol(spr("%c",plr->maze[gh->y[i]-top-gh->dy[i]][gh->x[i]-left-gh->dx[i]]))],
                    gh->glyph[i]));
          }
          if (gh->dy[i] == -1) {
               btuxmt(usrnum,spr("\x1B[%d;%dH%c\x1B[D\x1B[B%s",y,x,gh->glyph[i],
                    tile[atol(spr("%c",plr->maze[gh->y[i]-top-gh->dy[i]][gh->x[i]-left-gh->dx[i]]))]));
          }
          else if (gh->dy[i] == 1) {
               btuxmt(usrnum,spr("\x1B[%d;%dH%c\x1B[D\x1B[A%s",y,x,gh->glyph[i],
                    tile[atol(spr("%c",plr->maze[gh->y[i]-top-gh->dy[i]][gh->x[i]-left-gh->dx[i]]))]));
          }
          if (gh->eaten[i] == 0) {
               if (random(2) == 0) {
                    if (gh->dx[i] == 0) {
                         if (gh->x[i] < plr->x && plr->maze[gh->y[i]-top][gh->x[i]-left+1] != WALL) {
                              gh->dx[i]=1;
                              gh->dy[i]=0;
                         }
                         else if (plr->maze[gh->y[i]-top][gh->x[i]-left-1] != WALL) {
                              gh->dx[i]=-1;
                              gh->dy[i]=0;
                         }
                    }
                    else {
                         if (gh->y[i] < plr->y && plr->maze[gh->y[i]-top+1][gh->x[i]-left] != WALL) {
                              gh->dx[i]=0;
                              gh->dy[i]=1;
                         }
                         else if (plr->maze[gh->y[i]-top-1][gh->x[i]-left] != WALL) {
                              gh->dx[i]=0;
                              gh->dy[i]=-1;
                         }
                    }
               }
          }
          else {
               if (gh->dx[i] == 0) {
                    if (gh->x[i] < 41 && plr->maze[gh->y[i]-top][gh->x[i]-left+1] != WALL) {
                         gh->dx[i]=1;
                         gh->dy[i]=0;
                    }
                    else if (gh->x[i] > 41 && plr->maze[gh->y[i]-top][gh->x[i]-left-1] != WALL) {
                         gh->dx[i]=-1;
                         gh->dy[i]=0;
                    }
               }
               else {
                    if (gh->y[i] < 10 && plr->maze[gh->y[i]-top+1][gh->x[i]-left] != WALL) {
                         gh->dy[i]=1;
                         gh->dx[i]=0;
                    }
                    else if (gh->y[i] > 10 && plr->maze[gh->y[i]-top-1][gh->x[i]-left] != WALL) {
                         gh->dy[i]=-1;
                         gh->dx[i]=0;
                    }
               }
          }
     }
     else {
          if (gh->dx[i] == 0) {
               if (gh->x[i] < plr->x && plr->maze[gh->y[i]-top][gh->x[i]-left+1] != WALL) {
                    gh->dx[i]=1;
                    gh->dy[i]=0;
               }
               else if (plr->maze[gh->y[i]-top][gh->x[i]-left-1] != WALL) {
                    gh->dx[i]=-1;
                    gh->dy[i]=0;
               }
               else {
                    gh->dx[i]=1;
                    gh->dy[i]=0;
               }
          }
          else {
               if (gh->y[i] < plr->y && plr->maze[gh->y[i]-top+1][gh->x[i]-left] != WALL) {
                    gh->dy[i]=1;
                    gh->dx[i]=0;
               }
               else if (plr->maze[gh->y[i]-top-1][gh->x[i]-left] != WALL) {
                    gh->dy[i]=-1;
                    gh->dx[i]=0;
               }
               else {
                    gh->dy[i]=1;
                    gh->dx[i]=0;
               }
          }
          showscore(usrnum,0);
     }
     if (gh->eaten[i] == 1 && gh->x[i] == 41 && gh->y[i] == 10) {
          btuxmt(usrnum,spr("\x1B[10;41H%s",
               tile[atol(spr("%c",plr->maze[gh->y[i]-top][gh->x[i]-left]))]));
          gh->y[i]=top+8;
          gh->x[i]=i*2+left+19;
          gh->wait[i]=5;
          gh->eaten[i]=0;
          gh->scared[i]=0;
          gh->glyph[i]=GHOST;
          btuxmt(usrnum,spr("\x1B[%d;%dH%c",gh->y[i],gh->x[i],GHOST));
     }
}

void
collide(void)                 /* does Pacdude meet a ghost?                */
{
     int i;
     int j;

     for (i=0 ; i < GHOSTS ; i++) {
          if (gh->x[i] == plr->x && plr->y == gh->y[i]) {
               if (gh->scared[i] < 1 && gh->eaten[i] == 0) {
                    plr->dying=1;
                    for (j=0 ; j < GHOSTS ; j++) {
                         btuxmt(usrnum,spr("\x1B[%d;%dH%s",gh->y[j],gh->x[j],
                              tile[atol(spr("%c",plr->maze[gh->y[j]-top][gh->x[j]-left]))]));
                    }
               }
               else if (gh->eaten[i] == 0) {
                    plr->score=bonus[plr->chain]+plr->score;
                    plr->chain++;
                    gh->eaten[i]=1;
                    gh->glyph[i]=EATEN;
                    gh->scared[i]=0;
               }
          }
     }
}

void
huppac(void)                  /* user hung up                              */
{
     plr=player(usrnum);
     plr->playing=0;
     plr->pending=0;
     plr->state=0;
     btuech(usrnum,1);
     btuchi(usrnum,NULL);
}

void
clspac(void)                  /* system shut-down                          */
{
     clsbtv(pacbtv);
     clsmsg(pacmsg);
}

struct player *
player(int chan)              /* the record of a channel                   */
{
     struct player *p;

     if (chan < 0 || chan > nterms) {
          catastro("PLAYER ptr Error: %d",chan);
     }
     p=&blocks[chan/perblock][chan%perblock];
     return(p);
}
