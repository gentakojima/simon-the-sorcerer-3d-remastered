#include <assert.h>
#include <string.h>
#include <strings.h>

typedef unsigned char BYTE;
static BYTE *juego;
#define CAMPO(type,offset) (*(type*)(juego+(offset)))
#define FLAG(n) CAMPO(short,0xc18+2*(n))
#define stricmp strcasecmp
#include "recursos/plus/hint_state.h"

int main(void) {
    assert(!hintChapter() && !hintGroats() && !hintBit(0) && !hintOwn("YoYo"));
    _Alignas(void*) BYTE scene[0x3000]={0};
    juego=scene;
    FLAG(512)=6;
    FLAG(242)=0;
    FLAG(198)=1;
    assert(hintChapter()==1);
    FLAG(242)=1;
    FLAG(198)=2;
    FLAG(500)=20;
    assert(hintChapter()==2 && hintGroats()==20);
    FLAG(198)=4;
    assert(hintChapter()==4);

    FLAG(317)=1;
    assert(!hintBit(317));
    scene[0x2388+39]=0x21;
    scene[0x2388+249]=0x80;
    assert(hintBit(312) && hintBit(317) && hintBit(1999));
    assert(!hintBit(311) && !hintBit(313) && !hintBit(316) && !hintBit(318));
    assert(!hintBit(-1) && !hintBit(2000));

    BYTE one[4+sizeof(char*)]={0},two[sizeof one]={0};
    const char *a="YoYo",*b="WoodwormSign";
    memcpy(one+4,&a,sizeof a);
    memcpy(two+4,&b,sizeof b);
    assert(!hintOwn(a));
    CAMPO(BYTE*,0x28c8)=one;
    assert(hintOwn("yoyo") && !hintOwn("Yo") && !hintOwn(NULL));
    BYTE *last[2]={two,NULL},*head[2]={one,(BYTE*)last};
    memcpy(scene+0x26ac,head,sizeof head);
    CAMPO(BYTE*,0x28c8)=NULL;
    assert(hintOwn(a) && hintOwn("WOODWORMSIGN") && !hintOwn("Trophy"));
    last[0]=NULL;
    assert(!hintOwn(b));
    juego=NULL;
    return 0;
}
