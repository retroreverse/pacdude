/***************************************************************************
 *                                                                         *
 *   PACLIB.C                                                              *
 *                                                                         *
 *   Majorware's common routines, as linked into Pacdude 3.01-2: the       *
 *   registration check with its demo period, opening files, and output    *
 *   of RIPscrip commands.  Pacdude itself uses none of the RIP commands.  *
 *                                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"

int ripready=0;               /* 1 once ripnum[] is filled                 */
int nxtbut=0;                 /* place of the next button in the column    */
int butx[10]={510,510,510,510,510,510,510,510,510,510};
int buty[10]={0,20,40,60,80,100,120,140,160,180};

char regtxt[100];             /* work area, then text of the audit trail   */
char regtitle[100];           /* title for the audit trail                 */
char regcode[20];             /* activation code that belongs to this BBS  */

#include "pacdude.h"
#include "license.h"

struct demorec demorec;       /* demo record of the generic database       */
char demokey[25];             /* key of that record                        */
int regstat;                  /* 1 registered, 2 demo, 3 demo expired      */
int ripon[256];               /* 1 for channels that use RIP               */
char ripnum[1300][3];         /* RIP's two-digit numbers in base 36        */

/* The code is made of the BBS's registration number; "license.h" holds the
   constants.  regstat and the audit trail get the outcome. */

void
regcheck(                     /* registered, demo or expired?              */
char *name,                   /*   name and version of the module          */
int days,                     /*   length of the demo                      */
long factor,                  /*   constants of the check                  */
long divisor,
long addend,
char *key,                    /*   key of the demo record                  */
char *activation)             /*   what the sysop entered                  */
{
  long value;
  char *from;
  char *to;

  setmem(regtxt, 100, 0);
  value = atol(bturno);
  value = value * factor;
  value = value / divisor;
  value = value + addend;
  sprintf(regtxt, "%ld", value);
  setmem(regcode, 20, 0);
  to = regcode;
  from = regtxt;
  while (*from) {
    if (isdigit(*from)) {
      if ((*from-LICENSE_ZERO) % 2 == 0) {
        *to=*from+LICENSE_LETTER;
        to++;
      } else {
        *to = *from;
        to++;
      }
    }
    from++;
  }
  usrnum = -1;                /* messages belong to no user                */
  stzcpy(demokey, key, 50);
  sprintf(regtitle, "%s (c)1991-95 Majorware Inc. (800)321-3774", name);
  if (sameas(regcode, activation)) {
    sprintf(regtxt, "%s Reg# %s", name, activation);
    sprintf(regtitle, "%s (c)1991-95 Majorware Inc. (800)321-3774", name);
    shocst(regtxt, regtitle);
    regstat = 1;
    setbtv(genbb);
    if (qeqbtv(demokey, 1)) {
      gcrbtv(&demorec,1);
      demorec.registered = 1;
      upvbtv(&demorec, sizeof(struct demorec));
    }
  } else {
    setbtv(genbb);
    if (qeqbtv(demokey, 1)) {
      gcrbtv(&demorec,1);
      if (demorec.days > days) {
        sprintf(regtxt, "%s: DEMO EXPIRED", name);
        shocst(regtxt, regtitle);
        regstat = 3;
        return;
      }
    } else {
      setmem(&demorec, 30, 0);  /* Original: clears userid only */
      stzcpy(demorec.name, demokey, 25);
      demorec.days = 1;
      demorec.registered = 0;
      invbtv(&demorec, sizeof(struct demorec));
    }
    sprintf(regtxt, "%s demo %d/%d", name, demorec.days, days);
    shocst(regtxt, regtitle);
    regstat = 2;
  }
}

void
countday(void)                /* midnight: one more day of the demo        */
{
  if (regstat == 2) {
    setbtv(genbb);
    if (qeqbtv(demokey, 1)) {
      gcrbtv(&demorec,1);
      demorec.days++;
      upvbtv(&demorec, sizeof(struct demorec));
    }
  }
}

void
chkolder(char *mdfname)       /* refuse to run beside the older version    */
{
  FILE *fp;
  char text[80];

  if ((fp=fopen(mdfname, "rb")) != NULL) {
    fclose(fp);
    sprintf(text, "%s found. Please disable this older version to     avoid conflicts.", mdfname);
    catastro(text);
  }
}

BTVFILE *
opendata(char *path,char *name,int length)   /* open a Btrieve file in path*/
{
  char full[100];

  sprintf(full, "%s\\%s", path, name);
  return(opnbtv(full, length));
}

/* send a RIP command, if RIP is on */
void ripsend(char *text)
{
  char *line;

  if (ripready == 0) {
    catastro("RIP NOT INITIALIZED! USE INITRIP!");
  }
  if (ripison()) {
    line = spr("%s\r", text);
    btuxmt(usrnum, line);
  }
}

/* does the current user have RIP on? */
int ripison(void)
{
  return (ripon[usrnum]);
}

/* turn RIP off for the current user */
void ripoff(void)
{
  ripon[usrnum] = 0;
}

/* fill ripnum[], RIP off everywhere */
void initrip(void)
{
  char *digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  int i, hi, lo;

  if (ripready == 1) {
    catastro("RIP INITIALIZED MORE THAN ONCE!");
  }
  setmem(ripnum, sizeof(ripnum), 0);
  hi = lo = 0;
  for (i = 0; i < 1296; i++) {
    ripnum[i][0] = digits[hi];
    ripnum[i][1] = digits[lo];
    ripnum[i][2] = '\0';
    lo++;
    if (lo > 35) {
      lo = 0;
      hi++;
    }
  }
  ripready = 1;
  for (i = 0; i < 256; i++) {
    ripon[i] = 0;
  }
}

/* reset the windows */
void ripreset(void)
{
  ripsend("!|*");
}

/* text window */
void ripwindow(int x0, int y0, int x1, int y1, int n)
{
  char buf[50];

  setmem(buf, 50, 0);
  sprintf(buf, "!|w%s%s%s%s1%s", ripnum[x0], ripnum[y0], ripnum[x1],
          ripnum[y1], spr("%d", n));
  ripsend(buf);
}

/* viewport */
void ripview(int x0, int y0, int x1, int y1)
{
  char buf[50];

  setmem(buf, 50, 0);
  sprintf(buf, "!|v%s%s%s%s", ripnum[x0], ripnum[y0], ripnum[x1],
          ripnum[y1]);
  ripsend(buf);
}

/* remove all mouse fields */
void ripkill(void)
{
  ripsend("!|1K");
}

/* button */
void ripbutton(int x0, int y0, int x1, int y1, char *label, char *command)
{
  char buf[256];

  setmem(buf, 256, 0);
  sprintf(buf, "!|1U%s%s%s%s0000<>%s<>%s", ripnum[x0], ripnum[y0],
          ripnum[x1], ripnum[y1], label, command);
  ripsend(buf);
}

/* one of three button styles */
void ripstyle(int style, int pos)
{
  char buf[120];

  setmem(buf, 120, 0);
  switch (style) {
    case 0:
      sprintf(buf, "!|1B3C0K02010Q030E000F08%s0000000000003C|Y00000100",
              ripnum[pos]);
      break;
    case 1:
      sprintf(buf, "!|1B00000200LC030F000F08%s00000F07000000", ripnum[pos]);
      break;
    case 2:
      sprintf(buf, "!|1B0A0A020302020E000F08%s00000000000008", ripnum[pos]);
      break;
  }
  ripsend(buf);
}

/* rectangle */
void riprect(int x0, int y0, int x1, int y1)
{
  char buf[50];

  setmem(buf, 50, 0);
  sprintf(buf, "!|B%s%s%s%s", ripnum[x0], ripnum[y0], ripnum[x1],
          ripnum[y1]);
  ripsend(buf);
}

/* filled rectangle */
void ripbar(int x0, int y0, int x1, int y1)
{
  char buf[50];

  setmem(buf, 50, 0);
  sprintf(buf, "!|R%s%s%s%s", ripnum[x0], ripnum[y0], ripnum[x1],
          ripnum[y1]);
  ripsend(buf);
}

/* move the drawing position */
void ripmove(int x, int y)
{
  char buf[50];

  setmem(buf, 50, 0);
  sprintf(buf, "!|m%s%s", ripnum[x], ripnum[y]);
  ripsend(buf);
}

/* text */
void riptext(char *text)
{
  char buf[120];

  setmem(buf, 120, 0);
  sprintf(buf, "!|T%s", text);
  ripsend(buf);
}

/* font, direction and size */
void ripfont(int font, int direction, int size)
{
  char buf[50];

  setmem(buf, 50, 0);
  sprintf(buf, "!|Y%s%s%s00", ripnum[font], ripnum[direction],
          ripnum[size]);
  ripsend(buf);
}

/* drawing colour */
void ripcolor(int color)
{
  char buf[50];

  setmem(buf, 50, 0);
  sprintf(buf, "!|c%s", ripnum[color]);
  ripsend(buf);
}

/* next button of the menu column */
void addbutton(char *text)
{
  char command[30];

  setmem(command, 30, 0);
  sprintf(command, "%s^M", text);
  ripbutton(butx[nxtbut], buty[nxtbut], 0, 0, text, command);
  nxtbut++;
  if (nxtbut > 9) {
    nxtbut = 0;
  }
}

/* empty the menu column */
void clrbuttons(void)
{
  ripkill();
  ripquery("$RMF$");
  nxtbut = 0;
}

/* blank the rest of the menu column */
void fillbuttons(void)
{
  int i;

  for (i = nxtbut; i < 10; i++) {
    addbutton("");
  }
}

/* query a text variable */
void ripquery(char *text)
{
  char buf[50];

  setmem(buf, 50, 0);
  sprintf(buf, "!|1%c0000%s", 27, text);
  ripsend(buf);
}
