/***************************************************************************
 *                                                                         *
 *   PACDATA.C                                                             *
 *                                                                         *
 *   Pacdude 3.01-2: the tables and variables of the game.                 *
 *                                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "pacdude.h"

int fading[5]={' ',0x13,0xFA,0xF9,0xF8};    /* Pacdude's death, backwards  */

long bonus[4]={200L,400L,800L,1600L};       /* for 1st to 4th ghost eaten  */

char legend[14][2]={          /* maze text: character, what it stands for  */
     {'■',PILL},
     {' ',EMPTY},
     {'∙',DOT},
     {'╔',WALL},
     {'═',WALL},
     {'╗',WALL},
     {'╝',WALL},
     {'╚',WALL},
     {'║',WALL},
     {'─',WALL},
     {'╩',WALL},
     {'╠',WALL},
     {'╦',WALL},
     {'╣',WALL}
};

int left;                     /* screen column of the maze's left edge     */
int top;                      /* screen row of the maze's top edge         */
int legends;                  /* entries in legend[]                       */
char tile[7][20];             /* what to print for each kind of square     */
char mouths[4];               /* Pacdude with open and closed mouth        */
FILE *pacmsg;                 /* message file                              */
BTVFILE *pacbtv;              /* high score file                           */
struct player *plr;           /* current player                            */
char mazetxt[TXTSIZ];         /* the maze as the sysop wrote it            */
struct ghosts *allghosts;     /* ghosts of all channels                    */
struct ghosts *gh;            /* ghosts of the current player              */
struct hiscore hisc;          /* high score record                         */
unsigned perblock;            /* players in one block of memory            */
struct player **blocks;       /* the blocks of memory with the players     */
long spare;                   /* never used                                */

void
setsizes(void)                /* set size and place of the maze            */
{
     legends=14;
     left=20;
     top=4;
}
