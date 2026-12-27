#ifndef GAME_PLAYER_NAMES_H
#define GAME_PLAYER_NAMES_H

#include "xport.h"
#include "menu.h"

typedef struct PLAYER_NAME_EDIT
{
    char text[16];
    uint32 cursor;
} PLAYER_NAME_EDIT;

extern char player_names[2][10];
extern PLAYER_NAME_EDIT player_name_edits[2];
extern PLAYER_NAME_EDIT *active_name_edit;

void player_name_menu_init(void);
void player_name_menu_input(MENU_LABEL_ID object);

#endif
