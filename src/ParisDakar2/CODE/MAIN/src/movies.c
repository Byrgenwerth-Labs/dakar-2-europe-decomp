// movies.c -- the film behind the menus

#include "common.h"

/*
================
MoviesStartFrontendBackground

Tells the film player in which folder the films are
================
*/
void MoviesStartFrontendBackground(void)
{
    FMVChDir("\\DVD\\MOVIES\\");
}

/*
================
MoviesEndFrontendBackground

Ends the film player
================
*/
void MoviesEndFrontendBackground(void)
{
    FMVTerm();
}
