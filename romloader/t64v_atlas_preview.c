#include "t64v_atlas_preview.h"
#include "alternate_atlas_lz_stream.h"
#include "alternate_indexed_atlas_pipeline.h"
#include "alternate_glyph_rgba8888_batch.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
/* The decoder needs >70 KiB of temporary buffers. Vita thread stacks must
 * not carry them: one heap allocation owns every transient workspace. */
typedef struct {
    uint8_t compressed[4096];
    uint8_t decoded[16424];
    uint8_t atlas[32768];
    uint8_t tiles[20480];
    uint8_t rgba8888[40960];
} T64VAtlasWorkspace;
int t64v_atlas_preview_load(T64VRom *rom,T64VAtlasPreview *preview)
{
    T64VAtlasWorkspace *w;
    size_t n=0;
    int rc=-1;
    if(preview==NULL)return -1;
    preview->ready=0;
    if(rom==NULL || !rom->fully_verified)return -1;
    w=(T64VAtlasWorkspace*)malloc(sizeof(*w));
    if(w==NULL)return -1;
    if(t64v_rom_read(rom,0x006262A0U,w->compressed,sizeof(w->compressed))!=T64V_ROM_OK ||
       t64v_alternate_atlas_lz_stream(w->compressed,sizeof(w->compressed),
                                     w->decoded,sizeof(w->decoded),&n)!=0 ||
       n!=sizeof(w->decoded) ||
       t64v_alternate_indexed_atlas_pipeline(w->decoded,n,w->atlas,
           sizeof(w->atlas),w->tiles,sizeof(w->tiles),0)!=0 ||
       t64v_alternate_glyph_rgba8888_batch(w->tiles,sizeof(w->tiles),
           w->rgba8888,sizeof(w->rgba8888))!=0)
        goto done;
    /* Publish only complete validated output. Failed reloads never expose
     * partially decoded data via the ready flag. */
    memcpy(preview->rgba8888,w->rgba8888,sizeof(preview->rgba8888));
    preview->ready=1;
    rc=0;
done:
    free(w);
    return rc;
}
