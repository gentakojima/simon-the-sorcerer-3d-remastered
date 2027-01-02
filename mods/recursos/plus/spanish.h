/* 109. Only change the display copy. The engine retains the script,
   response indices, timing and original inventory descriptions in saves. */
#include <stdint.h>
typedef struct {
    uint64_t key;
    unsigned offset;
    unsigned short length,count;
} SpanishLine;
#include "spanish.inc"

static int reviseSpanish(WCHAR *text,int n,int capacity) {
    uint64_t key=14695981039346656037ULL;
    for (int i=0;i<n;i++) key=(key^(unsigned)text[i])*1099511628211ULL;
    int first=0,last=sizeof spanishLines/sizeof *spanishLines;
    while (first<last) {
        int mid=(first+last)/2;
        const SpanishLine *entry=spanishLines+mid;
        if (entry->key<key) {first=mid+1;continue;}
        if (entry->key>key) {last=mid;continue;}
        if (entry->length!=n) break;
        const unsigned short *edit=spanishEdits+entry->offset;
        WCHAR result[LINE_LEN];
        int src=0,dst=0;
        for (int i=0;i<entry->count;i++) {
            int start=edit[0],end=edit[1],size=edit[2];
            edit+=3;
            if (dst+start-src+size>=LINE_LEN) return n;
            while (src<start) result[dst++]=text[src++];
            src=end;
            while (size--) result[dst++]=*edit++;
        }
        if (dst+n-src>=capacity || dst+n-src>=LINE_LEN) return n;
        while (src<n) result[dst++]=text[src++];
        result[dst]=0;
        memcpy(text,result,(dst+1)*sizeof *text);
        return dst;
    }
    return n;
}

/* SetOption adds " 1. " to the display string, but the spoken line and the
   catalogue key have no number. Preserve the engine's own list labels. */
static int reviseSpanishChoice(WCHAR *text,int n,int capacity) {
    int start=0;
    while (start<n && text[start]>='0' && text[start]<='9') start++;
    if (start && start+2<n && text[start]=='.' && text[start+1]==' ') start+=2;
    else start=0;
    return start+reviseSpanish(text+start,n-start,capacity-start);
}
