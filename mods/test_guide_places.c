/* 102. Exercise the script flags and scene registries without a running game. */
#include <assert.h>
#include <stddef.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#define stricmp strcasecmp
#endif

typedef unsigned char BYTE;
static short flags[513];
static BYTE *fields[0x2c45];
/* The leading four bytes keep pointer fields aligned on a 64-bit host. */
static struct {BYTE header[0x2648];BYTE *entry[2];} controls;
#define FLAG(n) flags[n]
#define CAMPO(t,k) ((t)fields[k])
#define juego ((BYTE*)&controls+4)
#include "recursos/plus/guide_places.h"

typedef struct {BYTE header[8];const char *name;} Node;
typedef struct {BYTE header[0x30];BYTE *entry[2];} Registry;
typedef struct {char name[0x28];int status;} Pin;

int main(void) {
    NavPoint goals[GUIDE_MAX_GOALS];
    Node floor={{0},"GroundL5"},wall={{0},"Z2V2BIGTUNNELBLOCK"};
    Registry floors={{0},{(BYTE*)&floor,NULL}},walls={{0},{(BYTE*)&wall,NULL}};
    FLAG(512)=6;
    FLAG(242)=1;
    assert(!guideLand());
    fields[0x610]=(BYTE*)&floors+4;
    assert(guideLand()==1);
    floor.name="DWARFCAVEFLOOR01";
    assert(guideLand()==1);
    floor.name="Z2ROOM1FLOOR";
    assert(!guideLand());
    floor.name="cotfloor";
    assert(!guideLand());
    floor.name="GROUNDU3";
    assert(!guideLand());
    FLAG(242)=2;
    assert(guideLand()==2);
    FLAG(242)=0;
    assert(!guideLand());
    FLAG(242)=2;
    FLAG(512)=5;
    assert(!guideLand());
    FLAG(512)=6;

    assert(!guideGoals(0,GUIDE_PHONE,goals));
    assert(!guideGoals(1,-1,goals));
    assert(!guideGoals(2,GUIDE_STOP_COUNT,goals));
    for (int i=0;i<GUIDE_STOP_COUNT;i++) {
        const GuideStop *s=&guideStops[i];
        assert(s->name && s->name[0]);
        if (i==GUIDE_PHONE) continue;
        assert(s->land==1 || s->land==2);
        assert(navFinite(s->feet) && isfinite(s->lookX) && isfinite(s->lookY));
        assert(guideGoals(s->land,i,goals)==1);
        assert(goals[0].x==s->feet.x && goals[0].y==s->feet.y && goals[0].z==s->feet.z);
        assert(guideTransfer(3-s->land,i)==s->land);
        assert(guideGoals(3-s->land,i,goals)==2);
    }
    assert(guideTransfer(1,GUIDE_POLIGANIS)==2);
    assert(guideTransfer(2,GUIDE_ACRE)==1);
    assert(!guideTransfer(1,GUIDE_ACRE) && !guideTransfer(2,GUIDE_POLIGANIS));
    assert(!guideTransfer(1,GUIDE_PHONE) && !guideTransfer(2,GUIDE_PHONE));
    assert(guideGoals(1,GUIDE_POLIGANIS,goals)==2);
    assert(goals[0].y>-7025 && goals[1].x>-13988);
    assert(guideGoals(2,GUIDE_ACRE,goals)==2);
    assert(goals[0].y<-7435 && goals[1].x<-14254);
    fields[0x608]=(BYTE*)&walls+4;
    assert(!guideGoals(2,GUIDE_ACRE,goals));
    assert(guideGoals(1,GUIDE_ACRE,goals)==1 && goals[0].x>-10114);

    /* Stop before the broken bridge until the bridge itself is walkable. */
    Node bridge={{0},"brickbridge01"};
    BYTE *controller=(BYTE*)&bridge;
    controls.entry[0]=(BYTE*)&controller;
    assert(guideGoals(2,GUIDE_POLIGANIS,goals)==1 && goals[0].y<21688);
    controls.entry[0]=NULL;
    assert(guideGoals(2,GUIDE_POLIGANIS,goals)==1 && goals[0].y>23956 && goals[0].x<23212);

    assert(guideGoals(1,GUIDE_PHONE,goals)==5);
    assert(guideGoals(2,GUIDE_PHONE,goals)==6);
    Pin mine={"DWARFCAVE",0},church={"CHURCHISLAND",2},contest={"GNOMECONTEST",1};
    BYTE *pins[]={(BYTE*)&mine,(BYTE*)&church,(BYTE*)&contest};
    struct {BYTE header[8];BYTE **start,**end;} map={{0},pins,pins+3};
    fields[0x2c44]=(BYTE*)&map+4;
    assert(guideGoals(1,GUIDE_PHONE,goals)==5);
    mine.status=1;
    church.status=3;
    assert(guideGoals(1,GUIDE_PHONE,goals)==GUIDE_MAX_GOALS);
    assert(goals[1].z<-700 && goals[6].x<-29000);
    contest.status=2;
    assert(guideGoals(1,GUIDE_PHONE,goals)==GUIDE_MAX_GOALS-1);
    assert(guideGoals(2,GUIDE_PHONE,goals)==6);
    return 0;
}
