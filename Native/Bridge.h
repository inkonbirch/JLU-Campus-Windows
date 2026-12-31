#pragma once
struct CampusSession;
using CampusOnline = void (*)(void *,const char *);
CampusSession *campusCreate(const char *,const char *,const char *);
int campusRun(CampusSession *,void *,CampusOnline);
void campusStop(CampusSession *);
void campusFree(CampusSession *);
