/* $Id: highscore.c,v 1.2 1998/04/30 05:11:55 mrogre Exp $ */
/* Copyright (c) 1998 Joe Rumsey (mrogre@mediaone.net) */
#include "copyright.h"

#include <config.h>

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#ifdef HAVE_UNISTD_H
# include <unistd.h>
#endif
#include <sys/stat.h>
#ifdef HAVE_FCNTL_H
# include <fcntl.h>
#endif
#include <ctype.h>
#include <errno.h>
#include <pwd.h>
#include <string.h>
#ifdef __HAIKU__
# include <FindDirectory.h>
#endif
/* This is for ntohl, htonl. */
#include <netinet/in.h>

#include "Wlib.h"
#include "defs.h"
#include "struct.h"
#include "proto.h"
#include "data.h"

/*
 * The old global score file is gone.  It was shared by all users on the
 * machine, it was insecure, and the servers that kept the online list no
 * longer exist.  The game now keeps one personal list.
 */
#define NUM_MY_SCORES 20

/*
 * Where the personal score file lives.  On RenkuOS a user setting belongs in
 * ~/config/settings, not directly in the home directory.
 */
static const char *
score_file_name()
{
    static char name[1024 + 32];

#ifdef __HAIKU__
    char dir[1024];
    if (find_directory(B_USER_SETTINGS_DIRECTORY, -1, true, dir,
		       sizeof(dir)) == B_OK) {
	snprintf(name, sizeof(name), "%s/xgalaga-xgalscores", dir);
	return name;
    }
#endif
    {
	const char *home = getenv("HOME");
	if (home) {
	    snprintf(name, sizeof(name), "%s/.xgalscores", home);
	    return name;
	}
    }
    return NULL;
}

static char new_name[20];
static int nnpos=0;
static int my_thisplace = -1;

static struct high_score {
    char name[20];
    long score;
    long level;
} my_scores[NUM_MY_SCORES];

static void clear_scores()
{
    int i;

    for(i=0;i<NUM_MY_SCORES;i++) {
	my_scores[i].name[0]=0;
	my_scores[i].score = 0;
	my_scores[i].level = 0;
    }
}

void undo_name()
{
    W_ClearArea(baseWin, 
		WINWIDTH/2-(20*W_Textwidth), 250,
		(40*W_Textwidth), W_Textheight*2);
}

void do_name()
{
    char buf[21];
    static int init = 0;

    if(!init) {
	strcpy(new_name, getUsersFullName());
	nnpos = strlen(new_name);
	init = 1;
    }
    center_text("Great score! Enter your name:", 250, W_Red);
    sprintf(buf, "%s_", new_name);
    center_text(buf, 250 + W_Textheight, W_Cyan);
}

char *getUsersFullName()
{
    struct passwd *pass;
    char *comma;
    char *cp1, *cp2;
    static char fullname[80];

    /* Get user information from password file */
    if (!(pass = getpwuid(getuid())))
        return("Anonymous?");       /* Unknown user oops. */

    /* find a comma indicating further info after name */
    comma = strchr(pass->pw_gecos, ',');

    /* NULL out the comma */
    if (comma) *comma = '\0';

    /* Use the nickname if not null otherwise password file name */
    cp1 = pass->pw_gecos;
    cp2 = fullname;

    /* Search through the gecos field looking for an '&' which on very
     * old UNIX systems is supposed to be the users user name with the
     * first letter uppercased.
     */
    while(*cp1)
    {
        /* Look for the '&' symbol */
        if(*cp1 != '&')
            *cp2++ = *cp1++;
        else
        {
            /* A ha. Now copy the users name to be in place of '&' */
            strcpy(cp2, pass->pw_name);
       
            /* Convert the first letter to uppercase. */
            if(islower(*cp2))
                *cp2 = toupper(*cp2);

            /* Continue with the remaining string */
            while(*cp2) cp2++;
                cp1++;
        }
    }

    /* shorten to 20 chars */
    fullname[19] = 0;

    /* Return their name without any trailing stuff */
    return(fullname);
}

static void save_scores()
{
    int i;
    int hsf;
    long x;
    char my_file_name[1024 + 32];
    const char *name;

    if((name = score_file_name())) {
	snprintf(my_file_name, sizeof(my_file_name)-1, "%s", name);
	hsf = open(my_file_name, O_WRONLY | O_TRUNC | O_CREAT, 0644);
	if(hsf < 0) {
	    printf("Couldn't write scores file %s\n", my_file_name);
	    return;
	}
	for(i=0;i<NUM_MY_SCORES;i++) {
	    if(write(hsf, my_scores[i].name, 20) < 20)
		goto error;
	    x=htonl(my_scores[i].score);
	    if(write(hsf, &x, sizeof(long)) < (ssize_t)sizeof(long))
		goto error;
	    x=htonl(my_scores[i].level);
	    if(write(hsf, &x, sizeof(long)) < (ssize_t)sizeof(long))
		goto error;
	}
        close(hsf);
    }
	
    return;
  error:
    printf("Error saving high scores file %s\n", my_file_name);
    close(hsf);
    return;
}

void add_score(char *name, int score)
{
    int i,j;

    my_thisplace = -1;

    load_scores();

    for(i=0;i<NUM_MY_SCORES;i++) {
	if(score > my_scores[i].score) {
	    for(j=NUM_MY_SCORES-1;j>i;j--) {
		strcpy(my_scores[j].name, my_scores[j-1].name);
		my_scores[j].score = my_scores[j-1].score;
		my_scores[j].level = my_scores[j-1].level;
	    }
	    strcpy(my_scores[i].name, name);
	    my_scores[i].score = score;
	    my_scores[i].level = level;
	    my_thisplace = i;
	    break;
	}
    }
    save_scores();
}

int score_key(W_Event *ev)
{
    if(getting_name) {
	switch(ev->key) {
	  case 13:
	  case 10:
          case 269:
	    getting_name = 0;
	    add_score(new_name, score);
	    title_page = 1;
	    pagetimer = 600;
	    W_ClearWindow(baseWin);
	    break;
	  case 8:
	  case 127:
          case 264:
	    if(nnpos > 0) {
		nnpos--;
		new_name[nnpos] = 0;
	    }
	    break;
	  case 'u'+128:
	    nnpos = 0;
	    new_name[nnpos] = 0;
	    break;
	  default:
	    if(nnpos < 19) {
		new_name[nnpos++] = ev->key;
		new_name[nnpos] = 0;
	    }
	    break;
	}

	return 1;
    }
    return 0;
}


int check_score(int score)
{
    int i;

    load_scores(); /* in case someone else has gotten a high score */
    for(i=0;i<NUM_MY_SCORES;i++) {
	if(score > my_scores[i].score)
	    return 1;
    }

    my_thisplace = -1;
    return 0;
}


void show_scores()
{
    int i;
    char buf[128];
    W_Color color;

    W_SetRGB16(W_DarkGrey, random()%65535,random()%65535,random()%65535);

    color = W_DarkGrey;

    center_text("Your high scores", 112, W_Yellow);
    sprintf(buf, "Rank  Name                      Score   Level");
    center_text(buf, 112+W_Textheight, W_Yellow);
    W_MakeLine(baseWin, WINWIDTH/2-((strlen(buf)*W_Textwidth)/2), 123+W_Textheight,
	       WINWIDTH/2 + ((strlen(buf)*W_Textwidth)/2), 123+W_Textheight, W_Red);
    for(i=0;i<NUM_MY_SCORES;i++) {
	sprintf(buf, "  %2d. %-20.20s     %7ld %5ld", i+1, 
		my_scores[i].name, my_scores[i].score,my_scores[i].level);
	center_text(buf, 124+W_Textheight + i*W_Textheight, 
		    (i==my_thisplace ? color : W_Grey));
    }
}

void load_scores()
{
    int i;
    int hsf;
    char my_file_name[1024 + 32];
    const char *name;

    if((name = score_file_name())) {
	snprintf(my_file_name, sizeof(my_file_name)-1, "%s", name);
	hsf = open(my_file_name, O_RDONLY);
	if(hsf <0 ) {
	    /* A missing file only means that this is the first game. */
	    if (errno != ENOENT)
		printf("Trouble opening high scores file '%s'\n", my_file_name);
	    clear_scores();
	} else {
	    /*
	     * Read what the file holds.  An older file has fewer entries,
	     * so stop at the end of the file and leave the rest empty.
	     */
	    for(i=0;i<NUM_MY_SCORES;i++) {
		if(read(hsf, my_scores[i].name, 20) < 20)
		    break;
		if(read(hsf, &my_scores[i].score, sizeof(long)) < (ssize_t)sizeof(long))
		    break;
		if(read(hsf, &my_scores[i].level, sizeof(long)) < (ssize_t)sizeof(long))
		    break;
		my_scores[i].score = ntohl(my_scores[i].score);
		my_scores[i].level = ntohl(my_scores[i].level);
	    }
	    for(;i<NUM_MY_SCORES;i++) {
		my_scores[i].name[0]=0;
		my_scores[i].score = 0;
		my_scores[i].level = 0;
	    }
	}
	close(hsf);
    } else {
	printf("No home directory, so no personal score file.\n");
	clear_scores();
    }
}

void print_scores() {
    int i;
    
    load_scores();
    printf("\nYour High Scores:\n");
    printf("--------------------------------------\n");
    printf("%-20s %8s %8s\n", "name", "score", "level");
    printf("--------------------------------------\n");
    for(i=0;i<NUM_MY_SCORES;i++) {
	if(my_scores[i].score == 0)
	    break;
	printf("%-20s %8ld %8ld\n", my_scores[i].name, 
	       my_scores[i].score, my_scores[i].level);
    }
    printf("--------------------------------------\n");
}
